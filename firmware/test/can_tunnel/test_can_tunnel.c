/** CAN-04: independent Cyphal wire peer and actual Flow USB path. */
#include <string.h>
#include <math.h>
#include "unity.h"
#include "test_support.h"
#include "can_bridge.h"
#include "entry.h"
#include "meter.h"
#include "row_manager.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "settings.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "sim_control.h"
#include "error_codes.h"
static uint8_t firmware_mode;
static HalQueue *queue,*usb;static uint8_t node,remote;static uint64_t uid;
static sbb_Frame tx,rx;static unsigned calls;static FlowChannel called_channel;static uint32_t startup_memory;
static uint8_t usb_bytes[8192];static unsigned usb_len,usb_at;
static void round_rx(void){if(firmware_mode){sim_step(CONTEXT_CAN);return;}CanFrame f;while(hal_queue_receive(queue,&f,0)==ERR_OK)TEST_ASSERT_EQUAL(ERR_OK,can_bridge_on_frame(&f));}
static uint16_t crc16(const uint8_t *data,unsigned size)
{
 uint16_t crc=0xffff;
 for(unsigned i=0;i<size;i++){crc^=(uint16_t)data[i]<<8;for(unsigned n=0;n<8;n++)crc=crc&0x8000?(uint16_t)((crc<<1)^0x1021):(uint16_t)(crc<<1);}
 return crc;
}
static uint32_t message_id(unsigned source,unsigned subject,unsigned priority)
{return (priority<<26)|(3u<<21)|(subject<<8)|source;}
static uint32_t service_id(unsigned source,unsigned destination,unsigned service,unsigned request)
{return (5u<<26)|(1u<<25)|(request<<24)|(service<<14)|(destination<<7)|source;}
/* Wire peer encoder is independent of libcanard. Initial toggle is one. */
static void inject(uint32_t id,const uint8_t *data,unsigned size,unsigned tid,uint8_t corrupt)
{
 uint8_t bytes[604];unsigned length=size;
 if(size)memcpy(bytes,data,size);
 if(size>7){uint16_t crc=crc16(data,size);bytes[length++]=(uint8_t)(crc>>8);bytes[length++]=(uint8_t)crc;if(corrupt)bytes[length-1]^=1;}
 unsigned at=0,index=0;
 do {
  CanFrame frame={.id=id,.timestamp_us=hal_time_us()};unsigned n=length-at;if(n>7)n=7;
  if(n)memcpy(frame.data,bytes+at,n);at+=n;
  frame.data[n]=(uint8_t)(tid|(!index?0x80:0)|(at==length?0x40:0)|(!(index&1)?0x20:0));frame.len=n+1;
  sim_can_inject(&frame);round_rx();index++;
 }while(at<length);
}
static unsigned take_transfer(uint32_t mask,uint32_t expected,uint8_t *data,unsigned *tid)
{
 CanFrame frame;unsigned count=0,index=0;uint8_t first_tid=0;
 for(unsigned rounds=0;rounds<32;rounds++) {
  if(firmware_mode)sim_step(CONTEXT_CAN);else can_bridge_round();
  while(sim_can_take(&frame)) {
   if((frame.id&mask)!=expected)continue;
   TEST_ASSERT_GREATER_THAN(0,frame.len);uint8_t tail=frame.data[frame.len-1];
   if(!index){TEST_ASSERT_TRUE(tail&0x80);first_tid=tail&31;}else{TEST_ASSERT_FALSE(tail&0x80);TEST_ASSERT_EQUAL(first_tid,tail&31);}
   TEST_ASSERT_EQUAL(!(index&1),(tail>>5)&1);memcpy(data+count,frame.data,frame.len-1);count+=frame.len-1;index++;
   if(tail&0x40) {
    if(index>1){TEST_ASSERT_EQUAL(0,crc16(data,count));count-=2;}
    *tid=first_tid;return count;
   }
  }
 }
 TEST_FAIL_MESSAGE("No complete matching transfer");return 0;
}
static void handle(FlowChannel channel,const sbb_Frame *frame)
{calls++;called_channel=channel;flow_channel_reply_result(channel,frame->request_id,ERR_OK,0);}
static void deferred(FlowChannel channel,const sbb_Frame *frame)
{(void)channel;(void)frame;calls++;}
static void boot(uint8_t warm)
{
 firmware_mode=0;test_reset_all();can_bridge_startup_reset();diagnostics_init(0);internal_bus_init();settings_init();
 TEST_ASSERT_EQUAL(ERR_OK,hal_queue_create(32,sizeof(UsbEvent),&usb));TEST_ASSERT_EQUAL(ERR_OK,flow_channel_init(usb));
 TEST_ASSERT_EQUAL(ERR_OK,hal_queue_create(64,sizeof(CanFrame),&queue));TEST_ASSERT_EQUAL(ERR_OK,can_bridge_init(queue));
 sim_big_memory_usage(&startup_memory,NULL);can_bridge_node_id(&node);remote=node==1?2:1;hal_unique_id(&uid);
 if(warm)sim_advance_us(3001000);TEST_ASSERT_EQUAL(ERR_OK,can_bridge_confirm_management_peer(1,111,remote,hal_time_us()));
 calls=usb_len=usb_at=0;memset(&tx,0,sizeof tx);
}
void setUp(void) {boot(1);}
void tearDown(void) {}
static void comm(void)
{
 if(firmware_mode){sim_step(CONTEXT_COMM);return;}
 UsbEvent e;while(hal_queue_receive(usb,&e,0)==ERR_OK)TEST_ASSERT_EQUAL(ERR_OK,flow_channel_on_usb(&e));
 TEST_ASSERT_EQUAL(ERR_OK,can_bridge_comm_round());
}
static void flush(void)
{
 if(firmware_mode){sim_step(CONTEXT_COMM);sim_step(CONTEXT_CAN);usb_len+=sim_usb_take(usb_bytes+usb_len,sizeof usb_bytes-usb_len);return;}
 ErrorCode err=flow_channel_round();TEST_ASSERT_TRUE(err==ERR_OK||err==HAL_BUSY);
 usb_len+=sim_usb_take(usb_bytes+usb_len,sizeof usb_bytes-usb_len);can_bridge_round();
}
static void send_usb(void)
{
 uint8_t raw[600],wire[600];uint16_t len,size;
 TEST_ASSERT_EQUAL(ERR_OK,message_codec_encode(&tx,raw,sizeof raw,&len));TEST_ASSERT_EQUAL(ERR_OK,message_codec_frame(raw,len,wire,sizeof wire,&size));
 sim_usb_inject(wire,size);comm();flush();
}
static uint8_t usb_reply(void)
{
 unsigned end=usb_at;while(end<usb_len&&usb_bytes[end])end++;
 if(end==usb_len)return 0;if(end==usb_at){usb_at++;return usb_reply();}
 uint8_t raw[600];uint16_t len;
 TEST_ASSERT_EQUAL(ERR_OK,message_codec_unframe(usb_bytes+usb_at,end-usb_at,raw,sizeof raw,&len));usb_at=end+1;
 TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,len,&rx));if(rx.which_body==sbb_Frame_log_tag)return usb_reply();return 1;
}
static void hello(void)
{memset(&tx,0,sizeof tx);tx.request_id=1;tx.which_body=sbb_Frame_hello_tag;tx.body.hello.protocol_version=1;send_usb();TEST_ASSERT_TRUE(usb_reply());TEST_ASSERT_EQUAL(sbb_Frame_info_tag,rx.which_body);}
static void inject_tunnel(uint8_t request_kind,const uint8_t *raw,uint16_t len,uint8_t tid)
{
 uint8_t bytes[602];bytes[0]=(uint8_t)len;bytes[1]=(uint8_t)(len>>8);if(len)memcpy(bytes+2,raw,len);
 inject(service_id(remote,node,200,request_kind),bytes,len+2,tid,0);
}
static void inject_frame(uint8_t request_kind,uint8_t tid)
{
 uint8_t raw[600];uint16_t len;TEST_ASSERT_EQUAL(ERR_OK,message_codec_encode(&tx,raw,sizeof raw,&len));inject_tunnel(request_kind,raw,len,tid);
}
static unsigned take_tunnel(uint8_t request_kind,uint8_t *raw,unsigned *tid)
{
 uint8_t bytes[604];unsigned size=take_transfer(0x1fffffff,service_id(node,remote,200,request_kind),bytes,tid);
 TEST_ASSERT_GREATER_OR_EQUAL(2,size);unsigned len=(unsigned)bytes[0]|((unsigned)bytes[1]<<8);TEST_ASSERT_EQUAL(len+2,size);
 if(len)memcpy(raw,bytes+2,len);return len;
}
static void open_master_peer(void)
{
 hello();memset(&tx,0,sizeof tx);tx.request_id=33;tx.which_body=sbb_Frame_read_rows_tag;tx.target_board=111;send_usb();
 uint8_t raw[600];unsigned tid;TEST_ASSERT_EQUAL(0,take_tunnel(1,raw,&tid));
 inject_tunnel(0,NULL,0,(uint8_t)tid);comm();unsigned len=take_tunnel(1,raw,&tid);
 TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_EQUAL(33,rx.request_id);TEST_ASSERT_EQUAL_UINT64(111,rx.target_board);
 memset(&tx,0,sizeof tx);tx.request_id=33;tx.which_body=sbb_Frame_rows_state_tag;inject_frame(0,(uint8_t)tid);comm();flush();
 TEST_ASSERT_TRUE(usb_reply());TEST_ASSERT_EQUAL(sbb_Frame_rows_state_tag,rx.which_body);
}
static unsigned drain_responses(void)
{
 CanFrame f;unsigned n=0;can_bridge_round();while(sim_can_take(&f))if((f.id&0x1fffffff)==service_id(node,remote,200,0))n++;return n;
}
static void test_forwarded_read_rows_uses_reset_barrier_and_never_calls_local_handler(void)
{
 flow_channel_register(sbb_Frame_read_rows_tag,handle);open_master_peer();TEST_ASSERT_EQUAL(0,calls);
 tx.request_id=33;tx.which_body=sbb_Frame_read_rows_tag;tx.target_board=111;send_usb();TEST_ASSERT_TRUE(usb_reply());TEST_ASSERT_EQUAL(sbb_Frame_rows_state_tag,rx.which_body);TEST_ASSERT_EQUAL(0,calls);
 CanFrame f;while(sim_can_take(&f))TEST_ASSERT_FALSE((f.id&(1u<<25))&&((f.id>>14)&511)==200);
}
static void test_endpoint_executes_in_comm_and_replays_duplicate_flow_id(void)
{
 flow_channel_register(sbb_Frame_read_rows_tag,handle);tx.request_id=44;tx.target_board=uid;tx.which_body=sbb_Frame_read_rows_tag;
 inject_frame(1,0);TEST_ASSERT_EQUAL(0,calls);comm();TEST_ASSERT_EQUAL(1,calls);TEST_ASSERT_EQUAL(CHANNEL_CAN_TUNNEL,called_channel);flush();
 uint8_t raw[600];unsigned tid,len=take_tunnel(0,raw,&tid);TEST_ASSERT_EQUAL(0,tid);message_codec_decode(raw,(uint16_t)len,&rx);TEST_ASSERT_EQUAL(44,rx.request_id);
 inject_frame(1,1);comm();flush();len=take_tunnel(0,raw,&tid);TEST_ASSERT_EQUAL(1,tid);TEST_ASSERT_EQUAL(1,calls);TEST_ASSERT_EQUAL(0,usb_len);
}
static void test_async_endpoint_ack_is_receipt_only_and_result_uses_reverse_transfer(void)
{
 flow_channel_register(sbb_Frame_start_tag,deferred);tx.request_id=77;tx.which_body=sbb_Frame_start_tag;inject_frame(1,0);comm();flush();TEST_ASSERT_EQUAL(1,calls);
 uint8_t raw[600];unsigned tid;TEST_ASSERT_EQUAL(0,take_tunnel(0,raw,&tid));TEST_ASSERT_EQUAL(0,tid);
 sim_advance_us(1100000);TEST_ASSERT_EQUAL(ERR_OK,can_bridge_confirm_management_peer(1,111,remote,hal_time_us()));comm();
 /* A retry with the same Flow ID receives receipt, without executing again. */
 inject_frame(1,1);comm();TEST_ASSERT_EQUAL(1,calls);TEST_ASSERT_EQUAL(0,take_tunnel(0,raw,&tid));TEST_ASSERT_EQUAL(1,tid);
 flow_channel_reply_result(CHANNEL_CAN_TUNNEL,77,ERR_OK,0);flush();unsigned len=take_tunnel(1,raw,&tid);
 TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_EQUAL(77,rx.request_id);TEST_ASSERT_EQUAL(sbb_Frame_result_tag,rx.which_body);
 TEST_ASSERT_TRUE(flow_channel_tx_pending(flow_channel_epoch()));inject_tunnel(0,NULL,0,(uint8_t)tid);comm();
 /* Unrelated live logs may still be queued. They must advance instead of
  * retransmitting the completed high-priority Result. */
 flush();len=take_tunnel(1,raw,&tid);TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_EQUAL(sbb_Frame_log_tag,rx.which_body);
 inject_tunnel(0,NULL,0,(uint8_t)tid);comm();TEST_ASSERT_EQUAL(0,usb_len);
}
static void test_reverse_notification_ack_waits_for_complete_usb_delivery(void)
{
 open_master_peer();memset(&tx,0,sizeof tx);tx.request_id=33;tx.target_board=111;tx.which_body=sbb_Frame_samples_tag;tx.body.samples.data.size=512;memset(tx.body.samples.data.bytes,0x55,512);
 sim_usb_set_send_limit(0);inject_frame(1,0);comm();flush();comm();TEST_ASSERT_EQUAL(0,drain_responses());
 sim_usb_set_send_limit(3);flush();comm();TEST_ASSERT_EQUAL(0,drain_responses());
 sim_usb_set_send_limit(600);flush();comm();uint8_t raw[600];unsigned tid;TEST_ASSERT_EQUAL(0,take_tunnel(0,raw,&tid));TEST_ASSERT_EQUAL(0,tid);
 TEST_ASSERT_TRUE(usb_reply());TEST_ASSERT_EQUAL(sbb_Frame_samples_tag,rx.which_body);TEST_ASSERT_EQUAL_UINT64(111,rx.target_board);TEST_ASSERT_EQUAL(512,rx.body.samples.data.size);TEST_ASSERT_EQUAL(0,calls);
}
static void test_endpoint_retained_notification_retires_on_ack_even_with_new_priority_traffic(void)
{
 flow_channel_register(sbb_Frame_read_rows_tag,handle);tx.request_id=44;tx.which_body=sbb_Frame_read_rows_tag;inject_frame(1,0);comm();flush();
 uint8_t raw[600];unsigned tid;take_tunnel(0,raw,&tid);
 uint32_t epoch=flow_channel_epoch();memset(&tx,0,sizeof tx);tx.request_id=44;tx.which_body=sbb_Frame_samples_tag;tx.body.samples.data.size=512;
 TEST_ASSERT_EQUAL(ERR_OK,flow_channel_send_session(CHANNEL_CAN_TUNNEL,&tx,PRIORITY_VALUES,epoch,1));flush();TEST_ASSERT_TRUE(flow_channel_retained_pending(epoch));
 unsigned len=take_tunnel(1,raw,&tid);TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_EQUAL_UINT64(uid,rx.target_board);
 unsigned notice_tid=tid;memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_fault_tag;TEST_ASSERT_EQUAL(ERR_OK,flow_channel_send_session(CHANNEL_USB,&tx,PRIORITY_FAULT,epoch,0));
 memset(&tx,0,sizeof tx);tx.request_id=45;tx.which_body=sbb_Frame_read_rows_tag;inject_frame(1,1);comm();flush();take_tunnel(0,raw,&tid);TEST_ASSERT_EQUAL(1,tid);TEST_ASSERT_EQUAL(2,calls);
 inject_tunnel(0,NULL,0,(uint8_t)notice_tid);comm();TEST_ASSERT_FALSE(flow_channel_retained_pending(epoch));flush();take_tunnel(1,raw,&tid);
 inject_tunnel(0,NULL,0,(uint8_t)tid);comm();TEST_ASSERT_EQUAL(0,usb_len);
}
static void test_internal_keepalive_uses_no_client_request_id(void)
{
 open_master_peer();sim_advance_us(1000000);TEST_ASSERT_EQUAL(ERR_OK,can_bridge_confirm_management_peer(1,111,remote,hal_time_us()));comm();
 uint8_t raw[600];unsigned tid,len=take_tunnel(1,raw,&tid);TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));
 TEST_ASSERT_EQUAL(0,rx.request_id);TEST_ASSERT_EQUAL(sbb_Frame_ping_tag,rx.which_body);
 inject_tunnel(0,NULL,0,(uint8_t)tid);comm();
 /* Ping acknowledgement cannot be mistaken for a local user's pending ID. */
 flush();TEST_ASSERT_FALSE(usb_reply());
}
static void test_identity_loss_closes_virtual_session_and_old_first_frame_is_rejected(void)
{
 flow_channel_register(sbb_Frame_read_rows_tag,handle);tx.request_id=44;tx.which_body=sbb_Frame_read_rows_tag;inject_frame(1,0);comm();flush();uint8_t raw[600];unsigned tid;take_tunnel(0,raw,&tid);
 uint32_t epoch=flow_channel_epoch();can_bridge_forget_management_peer(1);comm();TEST_ASSERT_NOT_EQUAL(epoch,flow_channel_epoch());
 uint8_t linked;flow_channel_linked(&linked);TEST_ASSERT_FALSE(linked);
 sim_advance_us(100);TEST_ASSERT_EQUAL(ERR_OK,can_bridge_confirm_management_peer(1,111,remote,hal_time_us()));
 uint16_t len;message_codec_encode(&tx,raw,sizeof raw,&len);TEST_ASSERT_LESS_OR_EQUAL(5,len);
 CanFrame f={.id=service_id(remote,node,200,1),.timestamp_us=hal_time_us()-1,.len=(uint8_t)(len+3)};
 f.data[0]=(uint8_t)len;f.data[1]=0;memcpy(f.data+2,raw,len);f.data[len+2]=0xe1;
 TEST_ASSERT_EQUAL(ERR_OK,can_bridge_on_frame(&f));comm();TEST_ASSERT_EQUAL(1,calls);
 tx.request_id=45;inject_frame(1,2);comm();flush();take_tunnel(0,raw,&tid);TEST_ASSERT_EQUAL(2,calls);
}
static void test_lazy_tunnel_history_management_and_response_port_fit_five_kib(void)
{
 open_master_peer();uint32_t used;sim_big_memory_usage(&used,NULL);TEST_ASSERT_GREATER_THAN(startup_memory,used);TEST_ASSERT_LESS_OR_EQUAL(5u*1024u,used-startup_memory);
}
static void test_tunnel_only_keepalive_refreshes_the_endpoint_without_consuming_ids(void)
{
 flow_channel_register(sbb_Frame_read_rows_tag,handle);tx.request_id=44;tx.which_body=sbb_Frame_read_rows_tag;inject_frame(1,0);comm();flush();uint8_t raw[600];unsigned tid;take_tunnel(0,raw,&tid);
 uint32_t epoch=flow_channel_epoch();uint8_t linked;
 for(unsigned i=1;i<=4;i++){
  sim_advance_us(1000000);TEST_ASSERT_EQUAL(ERR_OK,can_bridge_confirm_management_peer(1,111,remote,hal_time_us()));
  memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_ping_tag;inject_frame(1,(uint8_t)i);comm();flush();TEST_ASSERT_EQUAL(0,take_tunnel(0,raw,&tid));
  flow_channel_linked(&linked);TEST_ASSERT_TRUE(linked);TEST_ASSERT_EQUAL(epoch,flow_channel_epoch());TEST_ASSERT_EQUAL(1,calls);
 }
 for(unsigned i=0;i<3;i++){sim_advance_us(1000000);TEST_ASSERT_EQUAL(ERR_OK,can_bridge_confirm_management_peer(1,111,remote,hal_time_us()));comm();flush();}
 flow_channel_linked(&linked);TEST_ASSERT_FALSE(linked);TEST_ASSERT_NOT_EQUAL(epoch,flow_channel_epoch());
}
static void start_remote_async(unsigned *user_tid,uint8_t lost_ack)
{
 open_master_peer();memset(&tx,0,sizeof tx);tx.request_id=77;tx.target_board=111;tx.which_body=sbb_Frame_start_tag;send_usb();uint8_t raw[600];
 unsigned len=take_tunnel(1,raw,user_tid);message_codec_decode(raw,(uint16_t)len,&rx);TEST_ASSERT_EQUAL(77,rx.request_id);
 if(!lost_ack){inject_tunnel(0,NULL,0,(uint8_t)*user_tid);comm();flush();TEST_ASSERT_FALSE(usb_reply());}
}
static void test_master_waits_for_real_result_after_receipt_beyond_rpc_timeout(void)
{
 unsigned user_tid;start_remote_async(&user_tid,0);
 /* Keep local USB Flow alive and the peer identity present beyond one second. */
 sim_advance_us(1500000);TEST_ASSERT_EQUAL(ERR_OK,can_bridge_confirm_management_peer(1,111,remote,hal_time_us()));comm();flush();TEST_ASSERT_FALSE(usb_reply());
 memset(&tx,0,sizeof tx);tx.request_id=77;tx.which_body=sbb_Frame_result_tag;tx.body.result.ok=1;inject_frame(1,0);comm();flush();
 uint8_t raw[600];unsigned tid;TEST_ASSERT_EQUAL(0,take_tunnel(0,raw,&tid));TEST_ASSERT_TRUE(usb_reply());TEST_ASSERT_EQUAL(77,rx.request_id);TEST_ASSERT_TRUE(rx.body.result.ok);
 /* The remote late duplicate is retired without another USB message. */
 inject_frame(1,1);comm();flush();TEST_ASSERT_EQUAL(0,take_tunnel(0,raw,&tid));TEST_ASSERT_FALSE(usb_reply());
}
static void test_result_can_arrive_before_the_receipt_ack(void)
{
 unsigned user_tid;start_remote_async(&user_tid,1);
 memset(&tx,0,sizeof tx);tx.request_id=77;tx.which_body=sbb_Frame_result_tag;tx.body.result.ok=1;inject_frame(1,0);comm();flush();
 uint8_t raw[600];unsigned tid;TEST_ASSERT_EQUAL(0,take_tunnel(0,raw,&tid));TEST_ASSERT_TRUE(usb_reply());TEST_ASSERT_EQUAL(77,rx.request_id);
 inject_tunnel(0,NULL,0,(uint8_t)user_tid);comm();flush();TEST_ASSERT_FALSE(usb_reply());
}
static void test_async_reverse_reply_after_usb_disconnect_cannot_take_can_control(void)
{
 unsigned user_tid;start_remote_async(&user_tid,0);sim_usb_connect(0);comm();flush();uint32_t epoch=flow_channel_epoch();
 memset(&tx,0,sizeof tx);tx.request_id=77;tx.which_body=sbb_Frame_result_tag;tx.body.result.ok=1;inject_frame(1,0);comm();flush();
 uint8_t raw[600];unsigned tid;TEST_ASSERT_EQUAL(0,take_tunnel(0,raw,&tid));TEST_ASSERT_FALSE(usb_reply());
 uint8_t linked;flow_channel_linked(&linked);TEST_ASSERT_FALSE(linked);TEST_ASSERT_EQUAL(epoch,flow_channel_epoch());TEST_ASSERT_EQUAL(CHANNEL_USB,flow_channel_active_channel());
}
static struct {uint8_t bytes[604],tid,toggle;unsigned len;} peer_rx[2];
static unsigned real_samples,real_chunks,real_results,real_receipts;
static uint32_t real_capture_id;static uint8_t real_last;
/* Independent peer: parses actual firmware CAN output, ACKs reverse traffic,
 * and never invokes an application handler or bypasses Flow dispatch. */
static void real_peer_drain(void)
{
 CanFrame f;
 while(sim_can_take(&f)){
  if(!(f.id&(1u<<25))||((f.id>>14)&511)!=200||((f.id>>7)&127)!=remote)continue;
  unsigned kind=(f.id>>24)&1;uint8_t tail=f.data[f.len-1];
  if(tail&0x80){peer_rx[kind].len=0;peer_rx[kind].tid=tail&31;peer_rx[kind].toggle=1;}
  TEST_ASSERT_EQUAL(peer_rx[kind].tid,tail&31);TEST_ASSERT_EQUAL(peer_rx[kind].toggle,(tail>>5)&1);peer_rx[kind].toggle^=1;
  TEST_ASSERT_LESS_OR_EQUAL(sizeof peer_rx[kind].bytes,peer_rx[kind].len+f.len-1);
  memcpy(peer_rx[kind].bytes+peer_rx[kind].len,f.data,f.len-1);peer_rx[kind].len+=f.len-1;
  if(!(tail&0x40))continue;
  unsigned size=peer_rx[kind].len;
  if(!(tail&0x80)){TEST_ASSERT_EQUAL(0,crc16(peer_rx[kind].bytes,size));size-=2;}
  TEST_ASSERT_GREATER_OR_EQUAL(2,size);unsigned len=(unsigned)peer_rx[kind].bytes[0]|((unsigned)peer_rx[kind].bytes[1]<<8);TEST_ASSERT_EQUAL(size,len+2);
  if(!kind){if(peer_rx[kind].tid==4){TEST_ASSERT_EQUAL(0,len);real_receipts++;}continue;}
  TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(peer_rx[kind].bytes+2,(uint16_t)len,&rx));
  if(rx.request_id==77&&rx.which_body==sbb_Frame_result_tag){TEST_ASSERT_TRUE(rx.body.result.ok);TEST_ASSERT_EQUAL(0,rx.body.result.error);real_results++;}
  else if(rx.request_id==77&&rx.which_body==sbb_Frame_samples_tag){
   TEST_ASSERT_EQUAL_UINT64(uid,rx.target_board);sbb_Samples *sample=&rx.body.samples;TEST_ASSERT_EQUAL(real_chunks,sample->index);
   TEST_ASSERT_FALSE(real_last);if(!real_chunks)real_capture_id=sample->capture_id;TEST_ASSERT_NOT_EQUAL(0,real_capture_id);TEST_ASSERT_EQUAL(real_capture_id,sample->capture_id);
   TEST_ASSERT_EQUAL(0,sample->data.size%2);TEST_ASSERT_LESS_OR_EQUAL(512,sample->data.size);
   for(unsigned n=0;n<sample->data.size;n+=2)TEST_ASSERT_EQUAL(4,(unsigned)sample->data.bytes[n]|((unsigned)sample->data.bytes[n+1]<<8));
   real_samples+=sample->data.size/2;real_chunks++;real_last=sample->last;
  }
  inject_tunnel(0,NULL,0,peer_rx[kind].tid);
 }
}
static void real_drive(uint32_t duration,uint8_t peer)
{
 for(uint32_t elapsed=0;elapsed<duration;elapsed+=100){
  sim_advance_us(100);sim_step(CONTEXT_SAFETY);sim_step(CONTEXT_RUNTIME);sim_step(CONTEXT_SYSTEM);sim_step(CONTEXT_CAN);sim_step(CONTEXT_COMM);
  if(peer)real_peer_drain();
 }
}
static void test_real_four_second_capture_over_can_keeps_result_and_samples_separate(void)
{
 test_reset_all();firmware_mode=1;static uint8_t regs[16];memset(regs,0,sizeof regs);regs[4]=0x0a;regs[5]=0x50;regs[8]=6;regs[9]=0x40;
 sim_add_i2c_word_device(BUS_I2C_INTERNAL,0x40,regs,sizeof regs);sim_add_backbone_expanders();firmware_start();
 real_drive(3100000,0);TEST_ASSERT_FALSE(sim_restart_requested());can_bridge_node_id(&node);remote=node==1?2:1;hal_unique_id(&uid);
 TEST_ASSERT_EQUAL(ERR_OK,can_bridge_confirm_management_peer(1,111,remote,hal_time_us()));
 memset(&tx,0,sizeof tx);tx.request_id=1;tx.which_body=sbb_Frame_hello_tag;tx.body.hello.protocol_version=1;inject_frame(1,0);comm();flush();
 uint8_t raw[600];unsigned tid,len=take_tunnel(0,raw,&tid);TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_EQUAL(sbb_Frame_info_tag,rx.which_body);
 memset(&tx,0,sizeof tx);tx.request_id=2;tx.target_board=uid;tx.which_body=sbb_Frame_read_rows_tag;inject_frame(1,1);comm();flush();
 len=take_tunnel(0,raw,&tid);TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_EQUAL(2,rx.request_id);TEST_ASSERT_EQUAL(sbb_Frame_rows_state_tag,rx.which_body);TEST_ASSERT_EQUAL(16,rx.body.rows_state.rows_count);
 for(unsigned row=0;row<16;row++)TEST_ASSERT_EQUAL(row,rx.body.rows_state.rows[row].row);
 TEST_ASSERT_EQUAL(ERR_OK,row_manager_configure_row(2,ROW_MODE_INPUT,OWNER_FLOW,0));real_drive(20000,0);RowStatus state;row_manager_row_state(2,&state);TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED,state.state);
 sim_set_row_mv(2,1200);float measured;TEST_ASSERT_EQUAL(ERR_OK,meter_measure_voltage(0,2,&measured));TEST_ASSERT_FLOAT_WITHIN(.001f,1.2f,measured);
 memset(&tx,0,sizeof tx);tx.request_id=3;tx.which_body=sbb_Frame_read_rows_tag;inject_frame(1,2);comm();flush();
 len=take_tunnel(0,raw,&tid);TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_EQUAL(sbb_Frame_rows_state_tag,rx.which_body);TEST_ASSERT_FLOAT_WITHIN(.001f,1.2f,rx.body.rows_state.rows[2].volts);
 real_drive(110000,0);memset(&tx,0,sizeof tx);tx.request_id=4;tx.which_body=sbb_Frame_read_rows_tag;inject_frame(1,3);comm();flush();
 len=take_tunnel(0,raw,&tid);TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_TRUE(isnan(rx.body.rows_state.rows[2].volts));sim_set_row_level(2,1);
 memset(peer_rx,0,sizeof peer_rx);real_samples=real_chunks=real_results=real_receipts=real_capture_id=real_last=0;
 memset(&tx,0,sizeof tx);tx.request_id=77;tx.which_body=sbb_Frame_capture_tag;tx.body.capture=(sbb_Capture){.rows=4,.rate_hz=1000,.duration_ms=4000};inject_frame(1,4);
 for(unsigned second=0;second<4;second++){
  real_drive(1000000,1);TEST_ASSERT_EQUAL(ERR_OK,can_bridge_confirm_management_peer(1,111,remote,hal_time_us()));
  memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_ping_tag;inject_frame(1,(uint8_t)(second+5));
 }
 real_drive(100000,1);
 TEST_ASSERT_EQUAL(1,real_receipts);TEST_ASSERT_EQUAL(1,real_results);TEST_ASSERT_TRUE(real_last);TEST_ASSERT_EQUAL(4000,real_samples);TEST_ASSERT_EQUAL(16,real_chunks);
 TEST_ASSERT_EQUAL(ERR_OK,meter_quiescent());TEST_ASSERT_FALSE(flow_channel_retained_pending(flow_channel_epoch()));TEST_ASSERT_FALSE(sim_restart_requested());
 TEST_ASSERT_EQUAL(0,sim_usb_take(usb_bytes,sizeof usb_bytes));
}

static void test_eight_deferred_requests_leave_wire_slots_for_results_and_bound_admission(void)
{
 open_master_peer();uint8_t raw[600];unsigned tid;
 for(unsigned i=0;i<8;i++){
  memset(&tx,0,sizeof tx);tx.request_id=100+i;tx.target_board=111;tx.which_body=sbb_Frame_start_tag;send_usb();
  unsigned len=take_tunnel(1,raw,&tid);TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_EQUAL(100+i,rx.request_id);
  inject_tunnel(0,NULL,0,(uint8_t)tid);comm();flush();TEST_ASSERT_FALSE(usb_reply());
 }
 memset(&tx,0,sizeof tx);tx.request_id=108;tx.target_board=111;tx.which_body=sbb_Frame_start_tag;send_usb();TEST_ASSERT_TRUE(usb_reply());TEST_ASSERT_EQUAL(COM_QUEUE_FULL,rx.body.error.code);
 memset(&tx,0,sizeof tx);tx.request_id=100;tx.which_body=sbb_Frame_result_tag;tx.body.result.ok=1;inject_frame(1,0);comm();flush();
 TEST_ASSERT_EQUAL(0,take_tunnel(0,raw,&tid));TEST_ASSERT_TRUE(usb_reply());TEST_ASSERT_EQUAL(100,rx.request_id);
 /* The ninth request's queue-full reply was transient, not cached success. */
 memset(&tx,0,sizeof tx);tx.request_id=108;tx.target_board=111;tx.which_body=sbb_Frame_start_tag;send_usb();unsigned len=take_tunnel(1,raw,&tid);
 TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_EQUAL(108,rx.request_id);
}
static void test_deferred_receipt_requires_a_complete_valid_flow_body_before_dispatch(void)
{
 flow_channel_register(sbb_Frame_start_tag,deferred);
 const uint8_t malformed[]={8,77,0x8a,1,1,0xff}; /* Valid envelope, invalid nested Start. */
 inject_tunnel(1,malformed,sizeof malformed,0);comm();flush();uint8_t raw[600];unsigned tid,len=take_tunnel(0,raw,&tid);
 TEST_ASSERT_GREATER_THAN(0,len);TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_EQUAL(sbb_Frame_error_tag,rx.which_body);TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,rx.body.error.code);
 TEST_ASSERT_EQUAL(0,calls);uint8_t linked;flow_channel_linked(&linked);TEST_ASSERT_FALSE(linked);
}
static void test_bulk_wrap_wait_is_not_counted_as_the_on_wire_rpc_deadline(void)
{
 open_master_peer();uint8_t raw[600];unsigned tid;
 for(unsigned i=0;i<30;i++){
  sim_advance_us(10000);memset(&tx,0,sizeof tx);tx.request_id=100+i;tx.target_board=111;tx.which_body=sbb_Frame_read_rows_tag;send_usb();
  take_tunnel(1,raw,&tid);memset(&tx,0,sizeof tx);tx.request_id=100+i;tx.which_body=sbb_Frame_rows_state_tag;inject_frame(0,(uint8_t)tid);comm();flush();TEST_ASSERT_TRUE(usb_reply());TEST_ASSERT_EQUAL(100+i,rx.request_id);
 }
 /* All 32 wire IDs are quarantined. This request is queued, not sent yet. */
 memset(&tx,0,sizeof tx);tx.request_id=131;tx.target_board=111;tx.which_body=sbb_Frame_read_rows_tag;send_usb();TEST_ASSERT_FALSE(usb_reply());
 sim_advance_us(1100000);TEST_ASSERT_EQUAL(ERR_OK,can_bridge_confirm_management_peer(1,111,remote,hal_time_us()));
 memset(&tx,0,sizeof tx);tx.request_id=1000;tx.which_body=sbb_Frame_ping_tag;send_usb();
 while(usb_reply())TEST_ASSERT_NOT_EQUAL(131,rx.request_id);
 sim_advance_us(1700000);TEST_ASSERT_EQUAL(ERR_OK,can_bridge_confirm_management_peer(1,111,remote,hal_time_us()));
 memset(&tx,0,sizeof tx);tx.request_id=1001;tx.which_body=sbb_Frame_ping_tag;send_usb();while(usb_reply())TEST_ASSERT_NOT_EQUAL(131,rx.request_id);
 unsigned len=take_tunnel(1,raw,&tid);TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_EQUAL(131,rx.request_id);
 /* The whole 1000 ms response window starts at real CAN admission. */
 sim_advance_us(900000);memset(&tx,0,sizeof tx);tx.request_id=131;tx.which_body=sbb_Frame_rows_state_tag;inject_frame(0,(uint8_t)tid);comm();flush();
 TEST_ASSERT_TRUE(usb_reply());TEST_ASSERT_EQUAL(131,rx.request_id);TEST_ASSERT_EQUAL(sbb_Frame_rows_state_tag,rx.which_body);
}

static void test_cold_guard_queues_known_boards_but_unknown_uid_is_reported_immediately(void)
{
 boot(0);hello();memset(&tx,0,sizeof tx);tx.request_id=43;tx.target_board=999;tx.which_body=sbb_Frame_read_rows_tag;send_usb();
 TEST_ASSERT_TRUE(usb_reply());TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD,rx.body.error.code);
 tx.request_id=44;tx.target_board=111;send_usb();TEST_ASSERT_FALSE(usb_reply());
 for(unsigned i=0;i<3;i++){
  sim_advance_us(i==2?1001000:1000000);TEST_ASSERT_EQUAL(ERR_OK,can_bridge_confirm_management_peer(1,111,remote,hal_time_us()));
  memset(&tx,0,sizeof tx);tx.request_id=1000+i;tx.which_body=sbb_Frame_ping_tag;send_usb();while(usb_reply())TEST_ASSERT_NOT_EQUAL(44,rx.request_id);
 }
 uint8_t raw[600];unsigned tid;TEST_ASSERT_EQUAL(0,take_tunnel(1,raw,&tid));inject_tunnel(0,NULL,0,(uint8_t)tid);comm();
 unsigned len=take_tunnel(1,raw,&tid);TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_EQUAL(44,rx.request_id);
 memset(&tx,0,sizeof tx);tx.request_id=44;tx.which_body=sbb_Frame_rows_state_tag;inject_frame(0,(uint8_t)tid);comm();flush();TEST_ASSERT_TRUE(usb_reply());TEST_ASSERT_EQUAL(sbb_Frame_rows_state_tag,rx.which_body);
}
static void test_lost_reset_reply_retries_receipt_before_forwarding_any_operation(void)
{
 hello();memset(&tx,0,sizeof tx);tx.request_id=33;tx.target_board=111;tx.which_body=sbb_Frame_start_tag;send_usb();uint8_t raw[600];unsigned first,tid;
 TEST_ASSERT_EQUAL(0,take_tunnel(1,raw,&first));sim_advance_us(100000);can_bridge_round();comm();
 TEST_ASSERT_EQUAL(0,take_tunnel(1,raw,&tid));TEST_ASSERT_NOT_EQUAL(first,tid);TEST_ASSERT_FALSE(usb_reply());
 inject_tunnel(0,NULL,0,(uint8_t)tid);comm();unsigned len=take_tunnel(1,raw,&tid);TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,(uint16_t)len,&rx));TEST_ASSERT_EQUAL(33,rx.request_id);TEST_ASSERT_EQUAL(sbb_Frame_start_tag,rx.which_body);
}
static void test_competing_controller_busy_is_not_retried_or_reported_as_timeout(void)
{
 hello();memset(&tx,0,sizeof tx);tx.request_id=33;tx.target_board=111;tx.which_body=sbb_Frame_start_tag;send_usb();uint8_t raw[600];unsigned tid;take_tunnel(1,raw,&tid);
 memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_error_tag;tx.body.error.code=HAL_BUSY;inject_frame(0,(uint8_t)tid);comm();comm();flush();
 TEST_ASSERT_TRUE(usb_reply());TEST_ASSERT_EQUAL(33,rx.request_id);TEST_ASSERT_EQUAL(HAL_BUSY,rx.body.error.code);
 CanFrame f;while(sim_can_take(&f))TEST_ASSERT_FALSE((f.id&(1u<<25))&&((f.id>>14)&511)==200);
}
int main(void)
{
 UNITY_BEGIN();RUN_TEST(test_cold_guard_queues_known_boards_but_unknown_uid_is_reported_immediately);RUN_TEST(test_lost_reset_reply_retries_receipt_before_forwarding_any_operation);RUN_TEST(test_competing_controller_busy_is_not_retried_or_reported_as_timeout);RUN_TEST(test_bulk_wrap_wait_is_not_counted_as_the_on_wire_rpc_deadline);RUN_TEST(test_eight_deferred_requests_leave_wire_slots_for_results_and_bound_admission);RUN_TEST(test_deferred_receipt_requires_a_complete_valid_flow_body_before_dispatch);RUN_TEST(test_real_four_second_capture_over_can_keeps_result_and_samples_separate);RUN_TEST(test_master_waits_for_real_result_after_receipt_beyond_rpc_timeout);RUN_TEST(test_result_can_arrive_before_the_receipt_ack);RUN_TEST(test_async_reverse_reply_after_usb_disconnect_cannot_take_can_control);RUN_TEST(test_lazy_tunnel_history_management_and_response_port_fit_five_kib);RUN_TEST(test_tunnel_only_keepalive_refreshes_the_endpoint_without_consuming_ids);RUN_TEST(test_internal_keepalive_uses_no_client_request_id);RUN_TEST(test_identity_loss_closes_virtual_session_and_old_first_frame_is_rejected);RUN_TEST(test_forwarded_read_rows_uses_reset_barrier_and_never_calls_local_handler);
 RUN_TEST(test_endpoint_executes_in_comm_and_replays_duplicate_flow_id);RUN_TEST(test_async_endpoint_ack_is_receipt_only_and_result_uses_reverse_transfer);
 RUN_TEST(test_reverse_notification_ack_waits_for_complete_usb_delivery);RUN_TEST(test_endpoint_retained_notification_retires_on_ack_even_with_new_priority_traffic);
 return UNITY_END();
}
