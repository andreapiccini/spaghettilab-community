/* Startup-only persistent large data. No SDK dependencies or hot-path work. */
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
typedef struct
{
    void **owner;
    void *block;
    uint32_t size;
} BigStaticSlot;

static BigStaticSlot big_static_slots[8];

static uint8_t bigStaticReserved(const void *p)
{
    for (unsigned i = 0; i < 8; ++i)
    {
        if (big_static_slots[i].owner && big_static_slots[i].block == p)
        {
            return 1;
        }
    }
    return 0;
}

ErrorCode hal_big_static_alloc(uint32_t size, void **slot)
{
    if (!size || !slot)
    {
        return HAL_INVALID_PARAM;
    }
    unsigned empty = 8;

    for (unsigned i = 0; i < 8; ++i)
    {
        BigStaticSlot *s = &big_static_slots[i];
        if (s->owner == slot)
        {
            if (s->size != size)
            {
                *slot = NULL;
                return HAL_INVALID_PARAM;
            }
            *slot = s->block;
            return ERR_OK;
        }
        if (!s->owner && empty == 8)
        {
            empty = i;
        }
    }
    *slot = NULL;
    if (empty == 8)
    {
        return SYS_OUT_OF_MEMORY;
    }
    void *block = NULL;
    ErrorCode err = hal_big_alloc(size, &block);
    if (err != ERR_OK)
    {
        return err;
    }
    big_static_slots[empty] = (BigStaticSlot){slot, block, size};
    *slot = block;
    return ERR_OK;
}

ErrorCode hal_big_static_release(void **slot)
{
    if (!slot)
    {
        return HAL_INVALID_PARAM;
    }

    for (unsigned i = 0; i < 8; ++i)
    {
        if (big_static_slots[i].owner == slot)
        {
            BigStaticSlot saved = big_static_slots[i];
            big_static_slots[i] = (BigStaticSlot){0};
            ErrorCode err = hal_big_free(saved.block);
            if (err != ERR_OK)
            {
                big_static_slots[i] = saved;
                *slot = saved.block;
                return err;
            }
            *slot = NULL;
            return ERR_OK;
        }
    }
    *slot = NULL;
    return HAL_UNKNOWN_ID;
}
#if !defined(ESP_PLATFORM)
static void bigStaticReset(void)
{
    for (unsigned i = 0; i < 8; ++i)
    {
        big_static_slots[i] = (BigStaticSlot){0};
    }
}
#endif
#else
static inline uint8_t bigStaticReserved(const void *p)
{
    (void)p;
    return 0;
}
#if !defined(ESP_PLATFORM)
static inline void bigStaticReset(void)
{
}
#endif
#endif
