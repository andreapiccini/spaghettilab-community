/** CAN-04: actual five contexts, independent Cyphal peer, two endpoint roles. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdatomic.h>
#include <string.h>
#include <time.h>
#include "entry.h"
#include "can_bridge.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "row_manager.h"
#include "safety_supervisor.h"
#include "health_supervisor.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "hal_sampler.h"
#include "hal_bus.h"
#include "power.h"
#include "internal_bus.h"
#include "system_tables.h"
#include "sim_control.h"
#include "error_codes.h"
#include "uavcan/node/GetInfo_1_0.h"
#include "capture_fixture_sbp.h"
/* PC fixture only: use the existing divisor range to tolerate OS preemption.
 * Firmware clocks, all D# thresholds and intentional Safety gaps stay intact.
 * The old fixture used divisor4 with host delays; preserve those wire/poll
 * intervals in firmware time while using divisor16. Never change target time. */
#define FIXTURE_CLOCK_DIVISOR 16u
#define PREVIOUS_CLOCK_DIVISOR 4u
#define PEER_UID UINT64_C(0x9988776655443322)
static sbb_Frame tx,decoded,usb_frame;
static uint8_t node,peer,mode,failed,hb_tid,request_tid,capture_tid,session,rows_seen,receipt,samples_done;
static uint8_t bytes[8192];static unsigned used;
static uint64_t heartbeat_at,ping_at,result_at,samples_at;
static uint32_t ids,wanted,result_seen,sample_count,sample_index,capture_id,peer_resets,acks;
static uint8_t fault_capture,fault_injected;static ErrorCode capture_error;
enum {FAULT_MISSING,FAULT_DELAYED,FAULT_SAFETY_GAP};
static uint8_t fault_kind;static HalQueue *fault_probe_queue;
static uint8_t sensor_register=4,sensor_readback[2];
static atomic_uint monitor_fault_age,monitor_fault_status,monitor_fault_seen;
static void observe_monitor_fault(uint8_t local,const Event *event)
{
 (void)local;ErrorCode expected=fault_kind==FAULT_SAFETY_GAP?SYS_WATCHDOG:PWR_READING_FAILED;
 if(event->len<2 || (uint16_t)(event->data[0]|((uint16_t)event->data[1]<<8))!=expected)return;
 PowerReading reading={0};ErrorCode status=power_last_reading(&reading);uint64_t now=hal_time_us();
 uint64_t age=now>=reading.timestamp_us?now-reading.timestamp_us:UINT64_MAX;
 atomic_store(&monitor_fault_age,age>UINT32_MAX?UINT32_MAX:(uint32_t)age);
 atomic_store(&monitor_fault_status,status);atomic_store(&monitor_fault_seen,1);
}
static struct {uint8_t bytes[604],tid,toggle;unsigned len;} transfers[2];
static void delay_us(unsigned us)
{
 uint64_t host=(uint64_t)us*FIXTURE_CLOCK_DIVISOR/PREVIOUS_CLOCK_DIVISOR;
 struct timespec t={(time_t)(host/1000000u),(long)(host%1000000u)*1000};
 nanosleep(&t,NULL);
}
static void fail_at(unsigned line) {fprintf(stderr,"CAN tunnel native failure at %u: role=%u id=%u result=%u samples=%u chunks=%u receipt=%u\n",line,mode,wanted,result_seen,sample_count,sample_index,receipt);fprintf(stderr,"Maximum HAL engine host sleep: %llu firmware us; monitor fault seen=%u age=%u status=0x%04x\n",(unsigned long long)sim_max_engine_sleep_us(),atomic_load(&monitor_fault_seen),atomic_load(&monitor_fault_age),atomic_load(&monitor_fault_status));
 Intervention history[16];uint8_t count=0;
 if(sim_context_created(CONTEXT_SAFETY)&&safety_supervisor_history(history,16,&count)==ERR_OK)
  for(unsigned i=0;i<count;i++)fprintf(stderr,"Safety intervention: code=0x%04x rows=0x%04x current=%d at=%llu\n",history[i].code,history[i].rows,history[i].current_ma,(unsigned long long)history[i].timestamp_us);
 failed=1;}
#define CHECK(x) do{if(!(x)){fail_at(__LINE__);return;}}while(0)
static uint16_t crc16(const uint8_t *p,unsigned n)
{uint16_t crc=0xffff;for(unsigned i=0;i<n;i++){crc^=(uint16_t)p[i]<<8;for(unsigned b=0;b<8;b++)crc=crc&0x8000?(uint16_t)((crc<<1)^0x1021):(uint16_t)(crc<<1);}return crc;}
static void emit(unsigned service,uint8_t request,const uint8_t *payload,unsigned size,uint8_t tid)
{
 uint8_t raw[604];CHECK(size<=602);if(size)memcpy(raw,payload,size);unsigned length=size;
 if(size>7){uint16_t crc=crc16(raw,size);raw[length++]=(uint8_t)(crc>>8);raw[length++]=(uint8_t)crc;}
 unsigned at=0,index=0;do{
  CanFrame f={.id=(5u<<26)|(1u<<25)|((uint32_t)request<<24)|(service<<14)|((uint32_t)node<<7)|peer,.timestamp_us=hal_time_us()};
  unsigned n=length-at;if(n>7)n=7;if(n)memcpy(f.data,raw+at,n);at+=n;
  f.data[n]=(uint8_t)(tid|(!index?0x80:0)|(at==length?0x40:0)|(!(index&1)?0x20:0));f.len=(uint8_t)(n+1);sim_can_inject(&f);index++;
  /* Native CAN input is a real 32-frame queue, unlike the unit-test pump. */
  if(at<length)delay_us(250);
 }while(at<length);
}
static void tunnel_emit(uint8_t request,const uint8_t *payload,unsigned size,uint8_t tid)
{
 uint8_t raw[602];CHECK(size<=600);raw[0]=(uint8_t)size;raw[1]=(uint8_t)(size>>8);if(size)memcpy(raw+2,payload,size);emit(200,request,raw,size+2,tid);
}
static void frame_emit(uint8_t request,uint8_t tid)
{
 uint8_t raw[600];uint16_t len;CHECK(message_codec_encode(&tx,raw,sizeof raw,&len)==ERR_OK);tunnel_emit(request,raw,len,tid);
}
static void information(uint8_t tid)
{
 uavcan_node_GetInfo_Response_1_0 info={0};for(unsigned i=0;i<8;i++)info.unique_id[i]=(uint8_t)(PEER_UID>>(8*i));
 info.protocol_version.major=1;info.software_vcs_revision_id=((uint64_t)1<<32)|1;
 const char name[]="native.tunnel";info.name.count=sizeof name-1;memcpy(info.name.elements,name,sizeof name-1);
 uint8_t raw[448];size_t size=sizeof raw;CHECK(uavcan_node_GetInfo_Response_1_0_serialize_(&info,raw,&size)>=0);emit(430,0,raw,(unsigned)size,tid);
}
static void usb_collect(void)
{
 used+=sim_usb_take(bytes+used,sizeof bytes-used);unsigned at=0;
 while(at<used){unsigned end=at;while(end<used&&bytes[end])end++;if(end==used)break;
  if(end>at){uint8_t raw[600];uint16_t len;
   CHECK(message_codec_unframe(bytes+at,(uint16_t)(end-at),raw,sizeof raw,&len)==ERR_OK);CHECK(message_codec_decode(raw,len,&usb_frame)==ERR_OK);
   if(usb_frame.request_id==wanted){
    if(usb_frame.which_body==sbb_Frame_info_tag)session=1;
    else if(usb_frame.which_body==sbb_Frame_rows_state_tag){CHECK(usb_frame.body.rows_state.rows_count==16);rows_seen=1;}
    else if(usb_frame.which_body==sbb_Frame_result_tag){CHECK(usb_frame.body.result.ok&&!usb_frame.body.result.error);result_seen=wanted;}
    else if(usb_frame.which_body==sbb_Frame_samples_tag){CHECK(usb_frame.target_board==PEER_UID);CHECK(usb_frame.body.samples.index==sample_index);sample_count+=usb_frame.body.samples.data.size/2;sample_index++;samples_done=usb_frame.body.samples.last;}
    else if(usb_frame.which_body==sbb_Frame_error_tag){CHECK(0);}
   }
  }
  at=end+1;
 }
 memmove(bytes,bytes+at,used-at);used-=at;
}
static void usb_send(uint8_t wait)
{
 uint8_t raw[600],wire[600];uint16_t len,size;tx.request_id=++ids;
 CHECK(message_codec_encode(&tx,raw,sizeof raw,&len)==ERR_OK);CHECK(message_codec_frame(raw,len,wire,sizeof wire,&size)==ERR_OK);
 if(wait)wanted=ids;sim_usb_inject(wire,size);
}
static void on_tunnel(uint8_t request,const uint8_t *raw,unsigned len,uint8_t tid)
{
 if(!request){
  if(mode==1){usb_collect();if(acks==1)CHECK(samples_done);acks++;return;}
  if(!len){if(tid==0)session=1;if(tid==capture_tid)receipt=1;return;}
  CHECK(message_codec_decode(raw,(uint16_t)len,&decoded)==ERR_OK);
  if(decoded.which_body==sbb_Frame_rows_state_tag&&decoded.request_id==44){
   CHECK(decoded.body.rows_state.rows_count==16);
   const sbb_RowInfo *row=&decoded.body.rows_state.rows[2];
   if(row->mode!=ROW_MODE_INPUT||row->state!=ROW_STATE_CONNECTED)
    fprintf(stderr,"Remote row 2: mode=%u state=%u error=0x%04x net=%u at=%llu\n",(unsigned)row->mode,(unsigned)row->state,(unsigned)row->last_error,(unsigned)row->net,(unsigned long long)hal_time_us());
   CHECK(row->mode==ROW_MODE_INPUT);CHECK(row->state==ROW_STATE_CONNECTED);rows_seen=1;
  }
  else CHECK(decoded.which_body!=sbb_Frame_error_tag);
  return;
 }
 if(mode==1){
  if(!len){peer_resets++;tunnel_emit(0,NULL,0,tid);return;}
  CHECK(message_codec_decode(raw,(uint16_t)len,&decoded)==ERR_OK);
  if(!decoded.request_id&&decoded.which_body==sbb_Frame_ping_tag){tunnel_emit(0,NULL,0,tid);return;}
  CHECK(decoded.target_board==PEER_UID);
  if(decoded.which_body==sbb_Frame_read_rows_tag){memset(&tx,0,sizeof tx);tx.request_id=decoded.request_id;tx.which_body=sbb_Frame_rows_state_tag;tx.body.rows_state.rows_count=16;for(unsigned i=0;i<16;i++)tx.body.rows_state.rows[i].row=i;frame_emit(0,tid);}
  else if(decoded.which_body==sbb_Frame_capture_tag){tunnel_emit(0,NULL,0,tid);result_at=hal_time_us()+1200000;samples_at=result_at+100000;}
  else CHECK(0);
 }else{
  CHECK(len&&message_codec_decode(raw,(uint16_t)len,&decoded)==ERR_OK);
  if(decoded.request_id==77&&decoded.which_body==sbb_Frame_result_tag){
   if(!decoded.body.result.ok||decoded.body.result.error)
    fprintf(stderr,"Remote capture result: ok=%u error=0x%04x position=%u at=%llu\n",(unsigned)decoded.body.result.ok,(unsigned)decoded.body.result.error,(unsigned)decoded.body.result.position,(unsigned long long)hal_time_us());
   if(fault_capture&&fault_injected&&!decoded.body.result.ok&&decoded.body.result.error)capture_error=decoded.body.result.error;
   else {CHECK(decoded.body.result.ok&&!decoded.body.result.error);result_seen=77;}
  }
  else if(decoded.request_id==77&&decoded.which_body==sbb_Frame_samples_tag){
   CHECK(!fault_capture); /* An aborted four-second capture cannot produce data. */
   CHECK(decoded.target_board!=PEER_UID);CHECK(decoded.body.samples.index==sample_index);CHECK(!samples_done);
   if(!sample_index)capture_id=decoded.body.samples.capture_id;CHECK(capture_id&&decoded.body.samples.capture_id==capture_id);
   for(unsigned i=0;i<decoded.body.samples.data.size;i+=2)CHECK(((unsigned)decoded.body.samples.data.bytes[i]|((unsigned)decoded.body.samples.data.bytes[i+1]<<8))==4);
   sample_count+=decoded.body.samples.data.size/2;sample_index++;samples_done=decoded.body.samples.last;
  }
  tunnel_emit(0,NULL,0,tid);
 }
}
static void tick(void)
{
 uint64_t now=hal_time_us();
 if(now>=heartbeat_at){CanFrame f={.id=(4u<<26)|(3u<<21)|(7509u<<8)|peer,.len=8,.timestamp_us=now};uint32_t up=10+(uint32_t)(now/1000000);for(unsigned i=0;i<4;i++)f.data[i]=(uint8_t)(up>>(8*i));f.data[7]=(uint8_t)(0xe0|(hb_tid++&31));sim_can_inject(&f);heartbeat_at=now+500000;}
 if(session&&now>=ping_at){
  memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_ping_tag;
  if(mode==1)usb_send(0);else frame_emit(1,request_tid++&31);
  ping_at=now+800000;
 }
 if(mode==1&&result_at&&now>=result_at){result_at=0;memset(&tx,0,sizeof tx);tx.request_id=wanted;tx.which_body=sbb_Frame_result_tag;tx.body.result.ok=1;frame_emit(1,request_tid++&31);}
 if(mode==1&&samples_at&&now>=samples_at){samples_at=0;memset(&tx,0,sizeof tx);tx.request_id=wanted;tx.target_board=PEER_UID;tx.which_body=sbb_Frame_samples_tag;tx.body.samples.capture_id=1;tx.body.samples.data.size=512;tx.body.samples.last=1;frame_emit(1,request_tid++&31);}
 if(mode==1)usb_collect();
 CanFrame f;while(sim_can_take(&f)){
  if(!(f.id&(1u<<25))||((f.id>>7)&127)!=peer)continue;unsigned service=(f.id>>14)&511;uint8_t tail=f.data[f.len-1],kind=(f.id>>24)&1;
  if(service==430&&kind){information(tail&31);continue;}
  if(service!=200)continue;
  if(tail&0x80){transfers[kind].len=0;transfers[kind].tid=tail&31;transfers[kind].toggle=1;}
  CHECK(transfers[kind].tid==(tail&31)&&transfers[kind].toggle==((tail>>5)&1));transfers[kind].toggle^=1;
  unsigned size=f.len-1;CHECK(transfers[kind].len+size<=sizeof transfers[kind].bytes);memcpy(transfers[kind].bytes+transfers[kind].len,f.data,size);transfers[kind].len+=size;
  if(!(tail&0x40))continue;size=transfers[kind].len;if(!(tail&0x80)){CHECK(crc16(transfers[kind].bytes,size)==0);size-=2;}
  CHECK(size>=2);unsigned len=(unsigned)transfers[kind].bytes[0]|((unsigned)transfers[kind].bytes[1]<<8);CHECK(len<=600&&size==len+2);
  on_tunnel(kind,transfers[kind].bytes+2,len,tail&31);if(failed)return;
 }
 CHECK(!sim_watchdog_fired());
 if(sim_restart_requested()) {
  HealthResetCause cause;
  CHECK(fault_capture&&fault_injected&&fault_kind==FAULT_SAFETY_GAP&&
        health_supervisor_peek_reset(&cause)==ERR_OK&&cause.cause==SYS_WATCHDOG&&cause.part==PART_SAFETY);
 }
}
static int wait_flag(uint8_t *flag,uint32_t timeout)
{
 uint64_t until=hal_time_us()+timeout;while(!*flag&&!failed&&hal_time_us()<until){tick();delay_us(500);}return *flag&&!failed;
}
static int prepare(uint8_t role)
{
 sim_reset();fault_injected=0;capture_error=ERR_OK;fault_probe_queue=NULL;atomic_store(&monitor_fault_seen,0);atomic_store(&monitor_fault_age,0);atomic_store(&monitor_fault_status,0);if(sim_set_clock_divisor(FIXTURE_CLOCK_DIVISOR)!=ERR_OK)return 0;mode=role;failed=hb_tid=request_tid=session=rows_seen=receipt=samples_done=0;used=ids=wanted=result_seen=sample_count=sample_index=capture_id=peer_resets=acks=0;
 capture_tid=255;heartbeat_at=ping_at=result_at=samples_at=0;memset(transfers,0,sizeof transfers);sim_set_big_memory_limit(2u*1024u*1024u);
 static uint8_t power[16];memset(power,0,sizeof power);power[4]=0x0a;power[5]=0x50;power[8]=6;power[9]=0x40;
 sim_add_i2c_word_device(BUS_I2C_INTERNAL,0x40,power,sizeof power);sim_add_backbone_expanders();
 if(fault_capture&&fault_kind==FAULT_SAFETY_GAP&&hal_queue_create(1,sizeof(HalCompletion),&fault_probe_queue)!=ERR_OK)return 0;
 if(role==1)firmware_start();else firmware_start_package(capture_fixture_sbp,sizeof capture_fixture_sbp);
 uint8_t observer;if(internal_bus_add_subscriber(LOG_SOURCE_DEBUG_CONTROL,SUBSCRIBER_SYSTEM_ACTION,observe_monitor_fault,&observer)!=ERR_OK||
  internal_bus_subscribe(TOPIC_SAFETY_FAULT,observer,NULL)!=ERR_OK)return 0;
 if(can_bridge_node_id(&node))return 0;peer=node==1?2:1;
 uint64_t until=hal_time_us()+4500000;CanManagementPeer identity;
 while(hal_time_us()<until&&!failed){tick();if(can_bridge_tunnels_ready()&&can_bridge_management_peer(PEER_UID,&identity)==ERR_OK)return 1;delay_us(500);}return 0;
}
static int proxy(void)
{
 if(!prepare(1)){fail_at(__LINE__);return 0;}memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_hello_tag;tx.body.hello.protocol_version=1;usb_send(1);if(!wait_flag(&session,1000000)){fail_at(__LINE__);return 0;}
 memset(&tx,0,sizeof tx);tx.target_board=PEER_UID;tx.which_body=sbb_Frame_read_rows_tag;usb_send(1);if(!wait_flag(&rows_seen,1500000)||peer_resets!=1){fail_at(__LINE__);return 0;}
 memset(&tx,0,sizeof tx);tx.target_board=PEER_UID;tx.which_body=sbb_Frame_capture_tag;tx.body.capture=(sbb_Capture){.rows=4,.rate_hz=1000,.duration_ms=4000};usb_send(1);
 sim_usb_set_send_limit(32);if(!wait_flag(&samples_done,4000000)||result_seen!=wanted||sample_count!=256){fail_at(__LINE__);return 0;}
 uint64_t until=hal_time_us()+500000;while(acks<2&&!failed&&hal_time_us()<until){tick();delay_us(500);}if(acks!=2){fail_at(__LINE__);return 0;}
 sim_usb_connect(0);session=0;until=hal_time_us()+100000;while(hal_time_us()<until&&!failed){tick();delay_us(500);}
 memset(&tx,0,sizeof tx);tx.request_id=wanted;tx.which_body=sbb_Frame_result_tag;tx.body.result.ok=1;frame_emit(1,request_tid++&31);
 until=hal_time_us()+100000;while(hal_time_us()<until&&!failed){tick();delay_us(500);}uint8_t linked;flow_channel_linked(&linked);return !linked&&!failed;
}
static int endpoint(void)
{
 if(!prepare(2)){fail_at(__LINE__);return 0;}tunnel_emit(1,NULL,0,request_tid++);if(!wait_flag(&session,1000000)){fail_at(__LINE__);return 0;}
 memset(&tx,0,sizeof tx);tx.request_id=44;tx.which_body=sbb_Frame_read_rows_tag;frame_emit(1,request_tid++);if(!wait_flag(&rows_seen,1000000)){fail_at(__LINE__);return 0;}
 sim_set_row_level(2,1);memset(&tx,0,sizeof tx);tx.request_id=77;tx.which_body=sbb_Frame_capture_tag;tx.body.capture=(sbb_Capture){.rows=4,.rate_hz=1000,.duration_ms=4000};capture_tid=request_tid++;frame_emit(1,capture_tid);
 if(!wait_flag(&receipt,1000000)||!wait_flag(&samples_done,5500000)){fail_at(__LINE__);return 0;}
 if(result_seen!=77||sample_count!=4000||sample_index!=16){fail_at(__LINE__);return 0;}
 uint8_t unused[16];return !sim_usb_take(unused,sizeof unused)&&!failed;
}
static int endpoint_i2c_fault(uint8_t analog,uint8_t kind,uint8_t terminal)
{
 if(!prepare(2)){fail_at(__LINE__);return 0;}
 tunnel_emit(1,NULL,0,request_tid++);if(!wait_flag(&session,1000000)){fail_at(__LINE__);return 0;}
 memset(&tx,0,sizeof tx);tx.request_id=44;tx.which_body=sbb_Frame_read_rows_tag;frame_emit(1,request_tid++);
 if(!wait_flag(&rows_seen,1000000)){fail_at(__LINE__);return 0;}
 sim_set_row_level(2,1);sim_set_row_mv(2,1234);
 memset(&tx,0,sizeof tx);tx.request_id=77;tx.which_body=sbb_Frame_capture_tag;
 tx.body.capture=(sbb_Capture){.rows=4,.analog=analog,.rate_hz=1000,.duration_ms=4000};
 capture_tid=request_tid++;frame_emit(1,capture_tid);
 uint64_t deadline=hal_time_us()+1000000;
 while(hal_time_us()<deadline&&!failed) {
  tick();if(receipt&&result_seen==77&&hal_sampler_quiescent()==HAL_BUSY)break;delay_us(500);
 }
 if(failed||!receipt||result_seen!=77||hal_sampler_quiescent()!=HAL_BUSY){fail_at(__LINE__);return 0;}
 deadline=hal_time_us()+20000;while(hal_time_us()<deadline&&!failed){tick();delay_us(500);}
 if(failed||hal_sampler_quiescent()!=HAL_BUSY||samples_done||sample_count){fail_at(__LINE__);return 0;}
 if(safety_supervisor_vport(1)!=ERR_OK||sim_get_signal(SIGNAL_VPORT_EN)!=1){fail_at(__LINE__);return 0;}
 printf("CAPTURE_I2C_FAULT_BEGIN analog=%u kind=%u at=%llu\n",analog,kind,(unsigned long long)hal_time_us());fflush(stdout);
 fault_injected=1;
 if(kind==FAULT_SAFETY_GAP) {
  PowerReading reading={0};if(power_last_reading(&reading)!=ERR_OK){fail_at(__LINE__);return 0;}
  /* DEC-POWER-10HZ permits a 150 ms-old snapshot. The former 5 ms
   * fixture no longer induced a fault. Derive the injection from the
   * public product contract; do not change the product threshold. */
  /* A whole-Safety stall also misses its existing 50 ms heartbeat.
   * Health is polled every 100 ms and may intervene before the 150 ms
   * Power deadline. Keep that protection enabled: this scenario requires
   * the real Safety-stall watchdog cause, plus independently stale data.
   * Missing/delayed-device scenarios still require PWR_READING_FAILED. */
  sim_context_pause(CONTEXT_SAFETY,1);deadline=hal_time_us()+POWER_READING_MAX_AGE_US+20000u;
  while(hal_time_us()<deadline) {
   (void)power_last_reading(&reading);
   if(hal_time_us()-reading.timestamp_us>POWER_READING_MAX_AGE_US)break;
   tick();delay_us(500);
  }
  /* Read the real HAL device while only its policy consumer is paused. This
   * proves the bus/engine/device remain responsive; no reading is injected. */
  HalCompletion probe;ErrorCode err=hal_bus_transfer(BUS_I2C_INTERNAL,0x40,&sensor_register,1,sensor_readback,2,(Completion){fault_probe_queue,0x7ffd});
  if(err==ERR_OK)err=hal_queue_receive(fault_probe_queue,&probe,10000);
  uint64_t age=hal_time_us()-reading.timestamp_us;
  uint8_t valid=err==ERR_OK&&probe.operation_id==0x7ffd&&probe.status==ERR_OK&&probe.length==2&&sensor_readback[0]==6&&sensor_readback[1]==0x40&&age>POWER_READING_MAX_AGE_US&&power_last_reading(&reading)==PWR_READING_FAILED;
  printf("SAFETY_GAP_SENSOR_PROBE valid=%u cache_age=%llu engine_sleep=%llu\n",valid,(unsigned long long)age,(unsigned long long)sim_max_engine_sleep_us());fflush(stdout);
  HealthResetCause cause={0};deadline=hal_time_us()+200000;
  while(health_supervisor_peek_reset(&cause)!=ERR_OK&&hal_time_us()<deadline&&!failed){tick();delay_us(500);}
  valid=valid&&!failed&&health_supervisor_peek_reset(&cause)==ERR_OK&&cause.cause==SYS_WATCHDOG&&cause.part==PART_SAFETY;
  sim_context_pause(CONTEXT_SAFETY,0);
  if(!valid){fail_at(__LINE__);return 0;}
 } else {
  ErrorCode err=kind==FAULT_DELAYED?sim_set_bus_latency(BUS_I2C_INTERNAL,100000):sim_remove_i2c_device(BUS_I2C_INTERNAL,0x40);
  if(err!=ERR_OK){fail_at(__LINE__);return 0;}
 }
 uint8_t observed=0;deadline=hal_time_us()+2000000;
 while(hal_time_us()<deadline&&!failed) {
  tick();uint8_t inhibited=0,count=0;Intervention records[16];
  if(hal_safety_output_state(&inhibited)!=ERR_OK||safety_supervisor_history(records,16,&count)!=ERR_OK){fail_at(__LINE__);return 0;}
  for(unsigned i=0;i<count;++i)if(records[i].code==(kind==FAULT_SAFETY_GAP?SYS_WATCHDOG:PWR_READING_FAILED)&&(records[i].rows&4)&&inhibited&&sim_get_signal(SIGNAL_VPORT_EN)==0)observed=1;
  if(observed&&atomic_load(&monitor_fault_seen))break;delay_us(500);
 }
 if(!observed||failed||samples_done||sample_count){fail_at(__LINE__);return 0;}
 if(terminal) {
  deadline=hal_time_us()+1000000;
  while(hal_time_us()<deadline&&!failed&&!capture_error){tick();delay_us(500);}
  if(failed||!capture_error||hal_sampler_quiescent()!=ERR_OK){fail_at(__LINE__);return 0;}
 }
 if(!atomic_load(&monitor_fault_seen)){fail_at(__LINE__);return 0;}
 if(kind==FAULT_SAFETY_GAP) {
  HealthResetCause cause;
  if(health_supervisor_peek_reset(&cause)!=ERR_OK||cause.cause!=SYS_WATCHDOG||cause.part!=PART_SAFETY||
     (capture_error!=MEAS_ROW_NOT_READY&&capture_error!=IO_TIMEOUT)){fail_at(__LINE__);return 0;}
 } else if(atomic_load(&monitor_fault_status)!=PWR_READING_FAILED){fail_at(__LINE__);return 0;}
 printf("CAPTURE_I2C_FAULT_OBSERVED analog=%u kind=%u terminal=%u error=0x%04x monitor_age=%u engine_sleep=%llu\n",analog,kind,terminal,capture_error,
  atomic_load(&monitor_fault_age),(unsigned long long)sim_max_engine_sleep_us());
 puts("CAPTURE_I2C_RESET_BEGIN");fflush(stdout);sim_reset();
 for(unsigned context=0;context<CONTEXT_COUNT;++context)if(sim_context_created((ContextId)context))return 0;
 puts("CAPTURE_I2C_RESET_COMPLETE");fflush(stdout);return 1;
}
static uint64_t host_time_us(void)
{
 struct timespec value;clock_gettime(CLOCK_MONOTONIC,&value);
 return (uint64_t)value.tv_sec*1000000u+(uint64_t)value.tv_nsec/1000u;
}
static int clock_contract(void)
{
 sim_reset();
 if(sim_set_clock_divisor(0)!=HAL_INVALID_PARAM||sim_set_clock_divisor(17)!=HAL_INVALID_PARAM||sim_set_clock_divisor(FIXTURE_CLOCK_DIVISOR)!=ERR_OK)return 0;
 uint64_t host=host_time_us(),firmware=hal_time_us();sim_advance_us(20000);
 uint64_t elapsed=hal_time_us()-firmware,wall=host_time_us()-host;
 if(elapsed<20000||wall<20000u*FIXTURE_CLOCK_DIVISOR||wall+16<elapsed*FIXTURE_CLOCK_DIVISOR)return 0;
 HalQueue *queue=NULL;if(hal_queue_create(2,sizeof(HalCompletion),&queue)!=ERR_OK)return 0;
 if(sim_set_clock_divisor(2)!=HAL_BUSY)return 0;
 HalCompletion event;host=host_time_us();firmware=hal_time_us();
 if(hal_queue_receive(queue,&event,20000)!=HAL_TIMEOUT)return 0;
 elapsed=hal_time_us()-firmware;wall=host_time_us()-host;
 if(elapsed<20000||wall<20000u*FIXTURE_CLOCK_DIVISOR||wall+16<elapsed*FIXTURE_CLOCK_DIVISOR)return 0;
 firmware=hal_time_us();if(hal_timer_start(20000,queue)!=ERR_OK)return 0;
 if(hal_queue_receive(queue,&event,100000)!=ERR_OK||event.operation_id!=HAL_OPERATION_TIMER||hal_time_us()-firmware<20000)return 0;
 sim_reset();host=host_time_us();firmware=hal_time_us();sim_advance_us(20000);
 elapsed=hal_time_us()-firmware;wall=host_time_us()-host;
 return elapsed>=20000&&wall+16>=elapsed&&wall<=elapsed+5000;
}
int main(int argc,char **argv)
{
 if(!clock_contract()){fprintf(stderr,"Native simulator clock/queue/timer contract failed\n");sim_reset();return 3;}

 if((argc==4||argc==5)&&!strcmp(argv[1],"--fault-capture")) {
  if(argc==5&&strcmp(argv[4],"--wait-terminal"))return 4;
  if((strcmp(argv[2],"analog")&&strcmp(argv[2],"digital"))||(strcmp(argv[3],"delayed")&&strcmp(argv[3],"missing")&&strcmp(argv[3],"safety-gap")))return 4;
  fault_capture=1;fault_kind=!strcmp(argv[3],"safety-gap")?FAULT_SAFETY_GAP:!strcmp(argv[3],"delayed")?FAULT_DELAYED:FAULT_MISSING;
  if(fault_kind==FAULT_SAFETY_GAP&&argc!=5)return 4;
  int ok=endpoint_i2c_fault(!strcmp(argv[2],"analog"),fault_kind,argc==5);
  if(!ok){fprintf(stderr,"Native active-capture I2C fault case failed\n");sim_reset();return 5;}
  return 0;
 }
 if(argc!=1)return 4;
 if(!proxy()){fprintf(stderr,"Native Flow proxy phase failed\n");sim_reset();return 1;}
 if(!endpoint()){fprintf(stderr,"Native Flow endpoint phase failed\n");sim_reset();return 2;}
 sim_reset();puts("Five-context CAN Flow proxy, deferred result, USB receipt and four-second firmware capture passed in 2 MiB PSRAM (host clock / 16)");return 0;
}
