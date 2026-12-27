/** PRG-01: independent standard SHA-256 vectors and split updates. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "sha256.h"
#include "hmac_sha256.h"

void setUp(void)
{
    test_reset_all();
}

void tearDown(void)
{
}

static void expect(const uint8_t digest[32], const char *hex)
{
    static const char digits[] = "0123456789abcdef";

    for (unsigned i = 0; i < 32; i++)
    {
        TEST_ASSERT_EQUAL(hex[2 * i], digits[digest[i] >> 4]);
        TEST_ASSERT_EQUAL(hex[2 * i + 1], digits[digest[i] & 15]);
    }
}

static void test_standard_vectors(void)
{
    Sha256 s;
    uint8_t digest[32];
    sha256_init(&s);
    sha256_final(&s, digest);
    expect(digest, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    sha256_init(&s);
    sha256_update(&s, (uint8_t *)"a", 1);
    sha256_update(&s, (uint8_t *)"bc", 2);
    sha256_final(&s, digest);
    expect(digest, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    const char *longVector = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    sha256_init(&s);
    sha256_update(&s, (const uint8_t *)longVector, 56);
    sha256_final(&s, digest);
    expect(digest, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    uint8_t block[1000];
    memset(block, 'a', sizeof block);
    sha256_init(&s);

    for (unsigned i = 0; i < 1000; i++)
    {
        sha256_update(&s, block, sizeof block);
    }
    sha256_final(&s, digest);
    expect(digest, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
}

static void test_hmac_vectors(void)
{
    HmacSha256 h;
    uint8_t key[131];
    uint8_t out[32];
    memset(key, 0x0b, 20);
    hmac_sha256_init(&h, key, 20);
    hmac_sha256_update(&h, (const uint8_t *)"Hi ", 3);
    hmac_sha256_update(&h, (const uint8_t *)"There", 5);
    hmac_sha256_final(&h, out);
    expect(out, "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");

    for (unsigned i = 0; i < sizeof h; i++)
    {
        TEST_ASSERT_EQUAL_UINT8(0, ((uint8_t *)&h)[i]);
    }
    hmac_sha256_init(&h, (const uint8_t *)"Jefe", 4);
    hmac_sha256_update(&h, (const uint8_t *)"what do ya want for nothing?", 28);
    hmac_sha256_final(&h, out);
    expect(out, "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
    memset(key, 0xaa, sizeof key);
    hmac_sha256_init(&h, key, sizeof key);
    const char *data = "Test Using Larger Than Block-Size Key - Hash Key First";
    hmac_sha256_update(&h, (const uint8_t *)data, (uint32_t)strlen(data));
    hmac_sha256_final(&h, out);
    expect(out, "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54");
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_standard_vectors);
    RUN_TEST(test_hmac_vectors);
    return UNITY_END();
}
