/** Test model of protected NVS. Bytes in host RAM are NOT encrypted hardware
 * storage; tests explicitly provision/unprovision this boundary. */
#include <string.h>
#include "hal_radio.h"
#include "sim_control.h"
#include "hmac_sha256.h"
#include "error_codes.h"
static uint8_t present=1,root=1,stored,key[32],fail_read,fail_write,fail_erase;
static uint64_t random_serial;
void sim_radio_secret_reset(int power_on)
{
    fail_read=fail_write=fail_erase=0;
    if(power_on){present=root=1;stored=0;crypto_wipe(key,sizeof key);random_serial=0;}
}
void sim_radio_secure_available(uint8_t partition,uint8_t protected_root)
{present=!!partition;root=!!protected_root;}
void sim_radio_secret_fail_next(uint8_t read,uint8_t write,uint8_t erase)
{fail_read=read;fail_write=write;fail_erase=erase;}
ErrorCode hal_radio_secret_get(uint8_t psk[32])
{
    if(!psk)return HAL_INVALID_PARAM;
    memset(psk,0,32);if(!present||!root)return HAL_NOT_SUPPORTED;
    if(fail_read){fail_read=0;return HAL_IO;}
    if(!stored)return HAL_UNKNOWN_ID;
    memcpy(psk,key,32);return ERR_OK;
}
ErrorCode hal_radio_secret_set(const uint8_t psk[32])
{
    if(!psk)return HAL_INVALID_PARAM;
    if(!present||!root)return HAL_NOT_SUPPORTED;
    uint8_t failure=fail_write;fail_write=0;
    if(failure==1)return HAL_IO;
    memcpy(key,psk,32);stored=1;
    if(failure==3)fail_erase=1; /* ambiguous commit followed by failed revocation */
    if(failure==4){key[0]^=1;return ERR_OK;} /* acknowledged corrupt write */
    return failure?HAL_IO:ERR_OK; /* mode2 models an unknown commit outcome */
}
ErrorCode hal_radio_secret_erase(void)
{
    if(!present)return ERR_OK;
    if(fail_erase){fail_erase=0;return HAL_IO;}
    crypto_wipe(key,32);stored=0;return ERR_OK;
}
ErrorCode hal_radio_random(uint8_t *bytes,uint16_t len)
{
    if(!bytes||!len||len>64)return HAL_INVALID_PARAM;
    crypto_wipe(bytes,len);uint8_t on=0;(void)hal_radio_status(&on);if(!on)return HAL_BUSY;
    uint8_t running=0;
    for(unsigned i=0;i<RADIO_TRANSPORT_COUNT;i++){
        RadioStatus status;if(hal_radio_link_status((RadioTransport)i,&status)==ERR_OK&&
            (status.state==RADIO_LISTENING||status.state==RADIO_CONNECTED))running=1;
    }
    if(!running)return HAL_BUSY;
    for(unsigned offset=0;offset<len;){
        if(random_serial==UINT64_MAX){crypto_wipe(bytes,len);return HAL_IO;}
        uint8_t serial[8],digest[32];uint64_t n=++random_serial;
        for(unsigned i=0;i<8;i++){serial[i]=(uint8_t)n;n>>=8;}
        Sha256 h;sha256_init(&h);sha256_update(&h,serial,sizeof serial);sha256_final(&h,digest);
        unsigned count=len-offset;if(count>32)count=32;memcpy(bytes+offset,digest,count);offset+=count;
        crypto_wipe(digest,sizeof digest);crypto_wipe(&h,sizeof h);
    }
    return ERR_OK;
}
