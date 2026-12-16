/** Actual storage diagnostic bodies, bounded NOR/retained HAL model. */
#include <string.h>
#include "unity.h"
#include "bench.h"
#include "hal_storage.h"
#include "error_codes.h"
static uint8_t flash[3*4096],rtc[256],kv[64];
static uint8_t *retained_pointer;
static uint32_t retained_size,erased_offset,erased_length;
static uint16_t key_seen,kv_length;
static unsigned reads,erases,writes,sets,kv_get_calls,boots,retained_calls;
static ErrorCode read_error,erase_error,write_error,kv_error,retained_error,boot_error;
void setUp(void)
{memset(flash,0,sizeof flash);memset(rtc,0xa5,sizeof rtc);memset(kv,0,sizeof kv);retained_pointer=rtc;retained_size=sizeof rtc;kv_length=4;reads=erases=writes=sets=kv_get_calls=boots=retained_calls=0;read_error=erase_error=write_error=kv_error=retained_error=boot_error=ERR_OK;}
void tearDown(void){}
static ErrorCode range(PartitionId p,uint32_t off,uint32_t n)
{if((unsigned)p>PARTITION_FW_1)return HAL_UNKNOWN_ID;return (uint64_t)off+n>sizeof flash?HAL_INVALID_PARAM:ERR_OK;}
ErrorCode hal_storage_read(PartitionId p,uint32_t off,uint8_t *data,uint32_t n)
{++reads;if(read_error)return read_error;ErrorCode e=range(p,off,n);if(e)return e;memcpy(data,flash+off,n);return ERR_OK;}
ErrorCode hal_storage_erase(PartitionId p,uint32_t off,uint32_t n)
{++erases;erased_offset=off;erased_length=n;if(erase_error)return erase_error;ErrorCode e=range(p,off,n);if(e)return e;TEST_ASSERT_EQUAL(0,off%4096);TEST_ASSERT_EQUAL(0,n%4096);memset(flash+off,255,n);return ERR_OK;}
ErrorCode hal_storage_write(PartitionId p,uint32_t off,const uint8_t *data,uint32_t n)
{++writes;if(write_error)return write_error;ErrorCode e=range(p,off,n);if(e)return e;for(uint32_t i=0;i<n;++i)if(data[i]&~flash[off+i])return HAL_IO;for(uint32_t i=0;i<n;++i)flash[off+i]&=data[i];return ERR_OK;}
ErrorCode hal_kv_set(uint16_t key,const uint8_t *data,uint16_t n)
{++sets;key_seen=key;if(kv_error)return kv_error;if(key==0x70)return HAL_NOT_SUPPORTED;TEST_ASSERT_EQUAL(4,n);memcpy(kv,data,n);kv_length=n;return ERR_OK;}
ErrorCode hal_kv_get(uint16_t key,uint8_t *data,uint16_t max,uint16_t *n)
{++kv_get_calls;key_seen=key;if(kv_error)return kv_error;TEST_ASSERT_EQUAL(64,max);memcpy(data,kv,kv_length>max?max:kv_length);*n=kv_length;return ERR_OK;}
ErrorCode hal_retained(uint8_t **zone,uint32_t *size)
{++retained_calls;if(retained_error)return retained_error;*zone=retained_pointer;*size=retained_size;return ERR_OK;}
ErrorCode hal_boot_info(uint8_t *slot,uint8_t *trial,uint8_t *failed)
{++boots;if(boot_error)return boot_error;*slot=1;*trial=1;*failed=0;return ERR_OK;}
static ErrorCode kv_set(char *key,char *value){char *a[]={"kv_set",key,value};return bench_kv_set(3,a);}
static ErrorCode part_write(char *p,char *off,char *text){char *a[]={"part_write",p,off,text};return bench_part_write(4,a);}
static ErrorCode part_read(char *p,char *off,char *n){char *a[]={"part_read",p,off,n};return bench_part_read(4,a);}
static ErrorCode retained_write(char *text){char *a[]={"retained_write",text};return bench_retained_write(2,a);}
static ErrorCode retained_read(void){char *a[]={"retained_read"};return bench_retained_read(1,a);}
static void test_invalid_inputs_never_modify_storage(void)
{TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,kv_set("65536","42"));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,kv_set("1","4294967296"));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,kv_set("1","-1"));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,part_write("6","0","ciao"));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,part_write("1","12bad","ciao"));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,part_write("1","0",""));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,part_read("1","0","65"));TEST_ASSERT_EQUAL(0,sets+reads+erases+writes);}
static void test_kv_exact_little_endian_and_hal_errors(void)
{TEST_ASSERT_EQUAL(ERR_OK,kv_set("0x11","42"));TEST_ASSERT_EQUAL(0x11,key_seen);uint8_t expected[4]={42,0,0,0};TEST_ASSERT_EQUAL_MEMORY(expected,kv,4);char *a[]={"kv_get","0x11"};TEST_ASSERT_EQUAL(ERR_OK,bench_kv_get(2,a));TEST_ASSERT_EQUAL(ERR_OK,kv_set("65535","4294967295"));for(unsigned i=0;i<4;++i)TEST_ASSERT_EQUAL(255,kv[i]);TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED,kv_set("0x70","1"));TEST_ASSERT_EQUAL(0x70,key_seen);kv_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,kv_set("1","1"));TEST_ASSERT_EQUAL(HAL_IO,bench_kv_get(2,a));kv_error=ERR_OK;kv_length=65;TEST_ASSERT_EQUAL(HAL_IO,bench_kv_get(2,a));}
static void test_cross_sector_text_erases_both_sectors_and_no_third(void)
{TEST_ASSERT_EQUAL(ERR_OK,part_write("1","4094","ciao"));TEST_ASSERT_EQUAL(1,reads);TEST_ASSERT_EQUAL(1,erases);TEST_ASSERT_EQUAL(0,erased_offset);TEST_ASSERT_EQUAL(8192,erased_length);TEST_ASSERT_EQUAL_MEMORY("ciao",flash+4094,4);TEST_ASSERT_EQUAL(255,flash[0]);TEST_ASSERT_EQUAL(255,flash[8191]);TEST_ASSERT_EQUAL(0,flash[8192]);TEST_ASSERT_EQUAL(ERR_OK,part_read("1","4094","4"));}
static void test_out_of_range_preflight_cannot_erase_a_valid_prefix(void)
{TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,part_write("1","12287","ciao"));TEST_ASSERT_EQUAL(1,reads);TEST_ASSERT_EQUAL(0,erases+writes);TEST_ASSERT_EQUAL(0,flash[8192]);TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,part_write("1","4294967295","ciao"));TEST_ASSERT_EQUAL(1,reads);TEST_ASSERT_EQUAL(0,erases+writes);}
static void test_read_erase_and_write_errors_stop_without_retry(void)
{read_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,part_write("1","0","ciao"));TEST_ASSERT_EQUAL(0,erases+writes);read_error=ERR_OK;erase_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,part_write("1","0","ciao"));TEST_ASSERT_EQUAL(0,writes);erase_error=ERR_OK;write_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,part_write("1","0","ciao"));TEST_ASSERT_EQUAL(1,writes);TEST_ASSERT_EQUAL(255,flash[0]);}
static void test_single_sector_acceptance_and_read_limit(void)
{TEST_ASSERT_EQUAL(ERR_OK,part_write("1","0","ciao"));TEST_ASSERT_EQUAL(4096,erased_length);TEST_ASSERT_EQUAL_MEMORY("ciao",flash,4);TEST_ASSERT_EQUAL(ERR_OK,part_read("1","0","4"));TEST_ASSERT_EQUAL(ERR_OK,part_read("1","0","64"));read_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,part_read("1","0","4"));}
static void test_retained_bounds_and_guards(void)
{retained_size=3;TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,retained_write("abc"));TEST_ASSERT_EQUAL(0xa5,rtc[0]);TEST_ASSERT_EQUAL(ERR_OK,retained_write("ab"));TEST_ASSERT_EQUAL(2,rtc[0]);TEST_ASSERT_EQUAL_MEMORY("ab",rtc+1,2);TEST_ASSERT_EQUAL(0xa5,rtc[3]);TEST_ASSERT_EQUAL(ERR_OK,retained_read());rtc[0]=3;TEST_ASSERT_EQUAL(HAL_IO,retained_read());retained_size=0;TEST_ASSERT_EQUAL(HAL_IO,retained_read());TEST_ASSERT_EQUAL(HAL_IO,retained_write("a"));retained_pointer=NULL;retained_size=256;TEST_ASSERT_EQUAL(HAL_IO,retained_write("a"));TEST_ASSERT_EQUAL(HAL_IO,retained_read());}
static void test_retained_maximum_and_corrupt_length(void)
{char text[252];memset(text,'x',sizeof text);text[250]=0;TEST_ASSERT_EQUAL(ERR_OK,retained_write(text));TEST_ASSERT_EQUAL(250,rtc[0]);TEST_ASSERT_EQUAL(0xa5,rtc[251]);TEST_ASSERT_EQUAL(ERR_OK,retained_read());text[250]='x';text[251]=0;TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,retained_write(text));TEST_ASSERT_EQUAL(250,rtc[0]);rtc[0]=251;TEST_ASSERT_EQUAL(HAL_IO,retained_read());retained_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,retained_read());TEST_ASSERT_EQUAL(HAL_IO,retained_write("abc"));}
static void test_boot_info_errors_and_argument_counts(void)
{char *a[]={"boot_info","extra"};TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,bench_boot_info(2,a));TEST_ASSERT_EQUAL(0,boots);TEST_ASSERT_EQUAL(ERR_OK,bench_boot_info(1,a));boot_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,bench_boot_info(1,a));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,bench_retained_read(2,a));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,bench_kv_set(2,a));}
int main(int argc,char **argv)
{(void)argv;UNITY_BEGIN();if(argc>1){RUN_TEST(test_invalid_inputs_never_modify_storage);RUN_TEST(test_cross_sector_text_erases_both_sectors_and_no_third);return UNITY_END();}RUN_TEST(test_invalid_inputs_never_modify_storage);RUN_TEST(test_kv_exact_little_endian_and_hal_errors);RUN_TEST(test_cross_sector_text_erases_both_sectors_and_no_third);RUN_TEST(test_out_of_range_preflight_cannot_erase_a_valid_prefix);RUN_TEST(test_read_erase_and_write_errors_stop_without_retry);RUN_TEST(test_single_sector_acceptance_and_read_limit);RUN_TEST(test_retained_bounds_and_guards);RUN_TEST(test_retained_maximum_and_corrupt_length);RUN_TEST(test_boot_info_errors_and_argument_counts);return UNITY_END();}
