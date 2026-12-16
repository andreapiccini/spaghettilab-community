/** FW-03 isolated transport boundary: real DSDL, writer and flash, fake RPC delivery. */
#include <string.h>
#include "unity.h"
#include "firmware_master.h"
#include "firmware_update.h"
#include "can_bridge.h"
#include "sim_control.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "sha256.h"
#include "error_codes.h"
#include "uavcan/node/ExecuteCommand_1_3.h"
#include "uavcan/file/Read_1_1.h"
static FirmwareWriter writer;static FirmwareManifest image;
static uint8_t bytes[513];static char path[FW_IMAGE_PATH_MAX+1];static uint16_t path_length;
static uint64_t local_uid;
static CanManagementPeer peers[2];static CanHandler read_handler,reply_handler;static CanReplayHandler replay_handler;
static uint8_t pending,node,tid,next_tid,control_wire[300],response_wire[300];static uint16_t control_size,response_size;
static unsigned requests,responses,cancellations;
static uint8_t permit_node,permit_tid;static uint32_t permit,serial;
ErrorCode can_bridge_management_peer(uint64_t uid,CanManagementPeer *out)
{for(unsigned i=0;i<2;i++)if(peers[i].unique_id==uid){*out=peers[i];return ERR_OK;}return COM_UNKNOWN_BOARD;}
ErrorCode can_bridge_management_source(uint8_t source,CanManagementPeer *out)
{for(unsigned i=0;i<2;i++)if(peers[i].node==source){*out=peers[i];return ERR_OK;}return COM_UNKNOWN_BOARD;}
ErrorCode can_bridge_serve_replay(uint16_t service,uint16_t extent,CanHandler handler,CanReplayHandler replay)
{TEST_ASSERT_EQUAL(408,service);TEST_ASSERT_EQUAL(300,extent);read_handler=handler;replay_handler=replay;return ERR_OK;}
uint32_t can_bridge_response_token(uint8_t source,uint16_t service,uint8_t id)
{return source==permit_node&&id==permit_tid&&service==408?permit:0;}
ErrorCode can_bridge_respond_tagged(uint8_t source,uint16_t service,uint8_t id,uint32_t token,const uint8_t *data,uint16_t size)
{
    TEST_ASSERT_EQUAL(408,service);
    if(source!=permit_node||id!=permit_tid||!token||token!=permit)return HAL_UNKNOWN_ID;
    TEST_ASSERT_LESS_OR_EQUAL(sizeof response_wire,size);memcpy(response_wire,data,size);response_size=size;responses++;permit=0;return ERR_OK;
}
void can_bridge_abandon_response(uint8_t source,uint16_t service,uint8_t id,uint32_t token)
{if(source==permit_node&&id==permit_tid&&service==408&&token==permit)permit=0;}
ErrorCode can_bridge_request_tagged(uint8_t destination,uint16_t service,uint8_t priority,const uint8_t *data,uint16_t size,uint32_t timeout,CanHandler handler,uint8_t *id)
{
    TEST_ASSERT_EQUAL(435,service);TEST_ASSERT_EQUAL(7,priority);TEST_ASSERT_EQUAL(500,timeout);
    if(pending)return HAL_BUSY;
    TEST_ASSERT_LESS_OR_EQUAL(sizeof control_wire,size);memcpy(control_wire,data,size);control_size=size;
    node=destination;tid=next_tid++&31;*id=tid;reply_handler=handler;pending=1;requests++;return ERR_OK;
}
ErrorCode can_bridge_cancel_request_tagged(uint8_t destination,uint16_t service,uint8_t id)
{if(pending&&destination==node&&service==435&&id==tid){pending=0;cancellations++;return ERR_OK;}return HAL_UNKNOWN_ID;}
static void control(uint8_t status,uint8_t proof)
{
    TEST_ASSERT_TRUE(pending);uavcan_node_ExecuteCommand_Response_1_3 response={0};response.status=status;
    if(proof) {
        response.output.count=36;for(unsigned i=0;i<4;i++)response.output.elements[i]=(uint8_t)(image.size>>(8*i));
        memcpy(response.output.elements+4,image.sha256,32);
        if(proof==2)response.output.elements[4]^=1;
    }
    uint8_t wire[48];size_t size=sizeof wire;
    TEST_ASSERT_EQUAL(0,uavcan_node_ExecuteCommand_Response_1_3_serialize_(&response,wire,&size));
    pending=0;reply_handler(node,wire,(uint16_t)size,tid);
}
static void command(uint16_t wanted,uint8_t destination)
{
    TEST_ASSERT_TRUE(pending);TEST_ASSERT_EQUAL(destination,node);
    uavcan_node_ExecuteCommand_Request_1_3 request;size_t size=control_size;
    TEST_ASSERT_EQUAL(0,uavcan_node_ExecuteCommand_Request_1_3_deserialize_(&request,control_wire,&size));
    TEST_ASSERT_EQUAL(wanted,request.command);TEST_ASSERT_EQUAL(path_length,request.parameter.count);
    TEST_ASSERT_EQUAL_MEMORY(path,request.parameter.elements,path_length);
}
static void round_once(void){(void)firmware_master_round();}
static void activate(const uint64_t *boards,uint8_t count)
{
    TEST_ASSERT_EQUAL(ERR_OK,firmware_master_start(&image,&writer,boards,count));round_once();round_once();
}
static void accepted(void){control(0,0);round_once();}
static void query(void){sim_advance_us(500000);round_once();command(FW_CONFIRM_COMMAND,2);}
static void read_at(uint8_t source,uint8_t id,uint64_t offset,const char *name,uint16_t length)
{
    uavcan_file_Read_Request_1_1 request={0};request.offset=offset;request.path.path.count=length;
    memcpy(request.path.path.elements,name,length);uint8_t wire[261];size_t size=sizeof wire;
    TEST_ASSERT_EQUAL(0,uavcan_file_Read_Request_1_1_serialize_(&request,wire,&size));
    permit_node=source;permit_tid=id;permit=++serial;read_handler(source,wire,(uint16_t)size,id);
}
static uavcan_file_Read_Response_1_1 file_response(void)
{
    uavcan_file_Read_Response_1_1 response;size_t size=response_size;
    TEST_ASSERT_EQUAL(0,uavcan_file_Read_Response_1_1_deserialize_(&response,response_wire,&size));return response;
}
void setUp(void)
{
    sim_reset();memset(&writer,0,sizeof writer);memset(&image,0,sizeof image);
    pending=node=tid=next_tid=permit_node=permit_tid=0;permit=serial=requests=responses=cancellations=0;
    read_handler=reply_handler=NULL;replay_handler=NULL;response_size=0;
    peers[0]=(CanManagementPeer){.unique_id=200,.node=2,.lifetime=1};
    peers[1]=(CanManagementPeer){.unique_id=300,.node=3,.lifetime=1};
    TEST_ASSERT_EQUAL(ERR_OK,hal_unique_id(&local_uid));
    for(unsigned i=0;i<sizeof bytes;i++)bytes[i]=(uint8_t)(i*17+33);
    image.size=sizeof bytes;strcpy(image.hardware,"backbone");strcpy(image.version,"1.2.3");
    Sha256 sha;sha256_init(&sha);sha256_update(&sha,bytes,sizeof bytes);sha256_final(&sha,image.sha256);
    TEST_ASSERT_EQUAL(ERR_OK,firmware_writer_prepare(&writer,sizeof bytes,image.sha256));
    TEST_ASSERT_EQUAL(ERR_OK,firmware_writer_erase(&writer));
    TEST_ASSERT_EQUAL(ERR_OK,firmware_writer_chunk(&writer,0,bytes,512));
    TEST_ASSERT_EQUAL(ERR_OK,firmware_writer_chunk(&writer,1,bytes+512,1));
    TEST_ASSERT_EQUAL(ERR_OK,firmware_writer_end(&writer));
    TEST_ASSERT_EQUAL(ERR_OK,firmware_manifest_path(&image,path,sizeof path,&path_length));
    TEST_ASSERT_EQUAL(ERR_OK,firmware_master_init());TEST_ASSERT_EQUAL(ERR_OK,firmware_master_can_init());
}
void tearDown(void){sim_reset();}
static void test_three_board_plan_uses_standard_commands_and_master_is_only_ready_last(void)
{
    uint64_t boards[]={local_uid,200,300};activate(boards,3);command(65533,2);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED,firmware_update_board(300));accepted();query();
    control(5,0);round_once();uint8_t ready=77;TEST_ASSERT_EQUAL(HAL_BUSY,firmware_master_result(&ready));
    sim_advance_us(500000);round_once();command(FW_CONFIRM_COMMAND,2);control(0,1);round_once();
    round_once();round_once();command(65533,3);accepted();sim_advance_us(500000);round_once();
    command(FW_CONFIRM_COMMAND,3);control(0,1);round_once();round_once();
    TEST_ASSERT_EQUAL(ERR_OK,firmware_master_result(&ready));TEST_ASSERT_EQUAL(1,ready);
    uint8_t slot,trial,failed;TEST_ASSERT_EQUAL(ERR_OK,hal_boot_info(&slot,&trial,&failed));
    TEST_ASSERT_EQUAL(0,slot);TEST_ASSERT_EQUAL(0,trial);TEST_ASSERT_FALSE(sim_restart_requested());
}
static void test_file_reads_are_deferred_and_cached_replay_never_reads_flash(void)
{
    uint64_t boards[]={200};activate(boards,1);accepted();
    read_at(2,7,0,path,path_length);TEST_ASSERT_EQUAL(0,responses);round_once();TEST_ASSERT_EQUAL(1,responses);
    uavcan_file_Read_Response_1_1 response=file_response();TEST_ASSERT_EQUAL(0,response._error.value);
    TEST_ASSERT_EQUAL(256,response.data.value.count);TEST_ASSERT_EQUAL_MEMORY(bytes,response.data.value.elements,256);
    uint8_t zero=0;TEST_ASSERT_EQUAL(ERR_OK,hal_storage_write(PARTITION_FW_1,0,&zero,1)); /* injected post-verification corruption */
    permit_node=2;permit_tid=7;permit=++serial;replay_handler(2,7);TEST_ASSERT_EQUAL(2,responses);
    response=file_response();TEST_ASSERT_EQUAL_MEMORY(bytes,response.data.value.elements,256);
    read_at(2,8,512,path,path_length);round_once();response=file_response();
    TEST_ASSERT_EQUAL(1,response.data.value.count);TEST_ASSERT_EQUAL(bytes[512],response.data.value.elements[0]);
    read_at(2,9,513,path,path_length);round_once();response=file_response();TEST_ASSERT_EQUAL(0,response.data.value.count);
}
static void test_wrong_source_identity_filename_and_offset_cannot_read(void)
{
    uint64_t boards[]={200};activate(boards,1);accepted();
    read_at(3,1,0,path,path_length);uavcan_file_Read_Response_1_1 response=file_response();TEST_ASSERT_EQUAL(13,response._error.value);
    peers[0].lifetime=2;read_at(2,2,0,path,path_length);response=file_response();TEST_ASSERT_EQUAL(13,response._error.value);
    peers[0].lifetime=1;char wrong[sizeof path];memcpy(wrong,path,sizeof path);wrong[20]^=1;
    read_at(2,3,0,wrong,path_length);response=file_response();TEST_ASSERT_EQUAL(13,response._error.value);
    read_at(2,4,514,path,path_length);response=file_response();TEST_ASSERT_EQUAL(22,response._error.value);
    TEST_ASSERT_EQUAL(0,response.data.value.count);
}
static void test_success_without_exact_confirmed_image_proof_does_not_advance(void)
{
    uint64_t boards[]={200,local_uid};activate(boards,2);accepted();query();control(0,0);round_once();
    uint8_t ready=0;TEST_ASSERT_EQUAL(FW_BOOT_FAILED,firmware_master_result(&ready));TEST_ASSERT_EQUAL(0,ready);
    TEST_ASSERT_EQUAL(2,requests);round_once();TEST_ASSERT_EQUAL(2,requests);
}
static void test_wrong_image_hash_proof_does_not_advance(void)
{
    uint64_t boards[]={200,local_uid};activate(boards,2);accepted();query();control(0,2);round_once();
    uint8_t ready=0;TEST_ASSERT_EQUAL(FW_BOOT_FAILED,firmware_master_result(&ready));
}
static void test_disconnect_finishes_current_but_does_not_start_next(void)
{
    uint64_t boards[]={200,300,local_uid};activate(boards,3);accepted();firmware_master_disconnect();
    query();control(0,1);round_once();round_once();uint8_t ready=0;
    TEST_ASSERT_EQUAL(FW_TRANSFER_INTERRUPTED,firmware_master_result(&ready));TEST_ASSERT_EQUAL(2,requests);
}
static void test_disconnect_before_admission_or_local_commit_does_not_start_board(void)
{
    uint64_t remote[]={200};TEST_ASSERT_EQUAL(ERR_OK,firmware_master_start(&image,&writer,remote,1));
    round_once();firmware_master_disconnect();round_once();TEST_ASSERT_EQUAL(0,requests);
    uint8_t ready=0;TEST_ASSERT_EQUAL(FW_TRANSFER_INTERRUPTED,firmware_master_result(&ready));
    uint64_t local[]={local_uid};TEST_ASSERT_EQUAL(ERR_OK,firmware_master_start(&image,&writer,local,1));
    round_once();TEST_ASSERT_EQUAL(ERR_OK,firmware_master_result(&ready));TEST_ASSERT_EQUAL(1,ready);
    firmware_master_disconnect();TEST_ASSERT_EQUAL(FW_TRANSFER_INTERRUPTED,firmware_master_result(&ready));
}
static void test_unverified_or_active_slot_and_unknown_peer_are_rejected(void)
{
    uint64_t boards[]={200};writer.state=FW_WRITER_RECEIVING;
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,firmware_master_start(&image,&writer,boards,1));writer.state=FW_WRITER_VERIFIED;
    writer.partition=PARTITION_FW_0;TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED,firmware_master_start(&image,&writer,boards,1));
    writer.partition=PARTITION_FW_1;boards[0]=999;TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD,firmware_master_start(&image,&writer,boards,1));
    TEST_ASSERT_EQUAL(0,requests);
}
static void test_start_timeout_retries_three_times_and_never_reboots(void)
{
    uint64_t boards[]={200,local_uid};activate(boards,2);
    for(unsigned i=0;i<3;i++) {
        sim_advance_us(500001);round_once();
        if(i<2){sim_advance_us(500000);round_once();}
    }
    uint8_t ready=0;TEST_ASSERT_EQUAL(FW_TRANSFER_INTERRUPTED,firmware_master_result(&ready));
    TEST_ASSERT_EQUAL(3,requests);TEST_ASSERT_EQUAL(3,cancellations);TEST_ASSERT_FALSE(sim_restart_requested());
}
static void test_remote_hardware_rejection_preserves_specific_error(void)
{
    uint64_t boards[1]={200};activate(boards,1);TEST_ASSERT_TRUE(pending);
    uavcan_node_ExecuteCommand_Response_1_3 response={0};response.status=4;response.output.count=2;
    response.output.elements[0]=(uint8_t)FW_HARDWARE_MISMATCH;response.output.elements[1]=(uint8_t)(FW_HARDWARE_MISMATCH>>8);
    uint8_t wire[48];size_t size=sizeof wire;
    TEST_ASSERT_EQUAL(0,uavcan_node_ExecuteCommand_Response_1_3_serialize_(&response,wire,&size));
    pending=0;reply_handler(node,wire,(uint16_t)size,tid);round_once();uint8_t local_ready=0;
    TEST_ASSERT_EQUAL(FW_HARDWARE_MISMATCH,firmware_master_result(&local_ready));TEST_ASSERT_FALSE(local_ready);
}
int main(void)
{
    UNITY_BEGIN();RUN_TEST(test_three_board_plan_uses_standard_commands_and_master_is_only_ready_last);
    RUN_TEST(test_file_reads_are_deferred_and_cached_replay_never_reads_flash);
    RUN_TEST(test_wrong_source_identity_filename_and_offset_cannot_read);
    RUN_TEST(test_success_without_exact_confirmed_image_proof_does_not_advance);RUN_TEST(test_wrong_image_hash_proof_does_not_advance);
    RUN_TEST(test_disconnect_finishes_current_but_does_not_start_next);
    RUN_TEST(test_disconnect_before_admission_or_local_commit_does_not_start_board);
    RUN_TEST(test_unverified_or_active_slot_and_unknown_peer_are_rejected);
    RUN_TEST(test_start_timeout_retries_three_times_and_never_reboots);
    RUN_TEST(test_remote_hardware_rejection_preserves_specific_error);return UNITY_END();
}
