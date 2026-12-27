/**
 * @file svc_bus.c
 * @brief Internal bus services 0x0400-0x0404 (manual 7.8). Backlog: VM-05.
 *
 * Before calling internal_bus_* the topic must be declared by the package:
 * publish needs a topic of section 4 owned by this chapter, read a topic of
 * section 4 or a subscription resource, wait_topic / set_filter a
 * subscription resource for this chapter (or all chapters). Otherwise
 * IO_NOT_DECLARED (a program error: trap). The owner on the bus is
 * OWNER_PROTOTHREAD(pt).
 */
#include <math.h>
#include <string.h>

#include "internal_bus.h"
#include "device_registry.h"
#include "hal_platform_services.h"
#include "interpreter_private.h"

#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
#define LIGHT_SPAN(n) hal_latency_light_span(n)
#else
#define LIGHT_SPAN(n) ((void)0)
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
#include "runtime_services.h"
#endif
#define RESOURCE_ENTRY 8u
#define RESOURCE_SUBSCRIPTION 3u
#define ALL_CHAPTERS 0xFFFFu
#define OTHER_OWNER 0xFFFFu

/* Topic of section 4: 1 if declared; *owner_chapter set. */
static int topicInPackage(uint16_t network, uint16_t *ownerChapter)
{
    for (uint16_t i = 0; i < package.nTopics; i++)
    {
        const uint8_t *e = package.topics + i * TOPIC_ENTRY;
        if (rd16(e) == network)
        {
            *ownerChapter = rd16(e + 6);
            return 1;
        }
    }
    return 0;
}

/* Subscription resource for this chapter (or all chapters). */
static int subscriptionDeclared(uint16_t network, uint16_t chapter)
{
    for (uint16_t i = 0; i < package.nResources; i++)
    {
        const uint8_t *e = package.resources + i * RESOURCE_ENTRY;
        const uint16_t who = rd16(e + 4);
        if (e[0] == RESOURCE_SUBSCRIPTION && rd16(e + 2) == network &&
            (who == ALL_CHAPTERS || who == chapter))
        {
            return 1;
        }
    }
    return 0;
}

/* Subscriber of this protothread, created on first use. */
static ErrorCode subscriberOf(ProtothreadContext *ctx, uint8_t *subscriber)
{
    const uint8_t pt = ptOf(ctx);
    if (pt_subscriber[pt] == NO_SUBSCRIBER)
    {
        ErrorCode err = internal_bus_add_subscriber(
            OWNER_PROTOTHREAD(pt), SUBSCRIBER_PROTOTHREAD, NULL, &pt_subscriber[pt]);
        if (err != ERR_OK)
        {
            pt_subscriber[pt] = NO_SUBSCRIBER;
            return err;
        }
    }
    *subscriber = pt_subscriber[pt];
    return ERR_OK;
}

static ErrorCode check_owner(const ProtothreadContext *ctx, uint32_t topic)
{
    uint16_t owner;
    if (topic > 0xFFFFu || !topicInPackage((uint16_t)topic, &owner) || owner != ctx->chapter)
    {
        return IO_NOT_DECLARED;
    }
    return ERR_OK;
}

/* A driver chapter is a template shared by multiple instances. Its first
 * N owned package topics address the instance's topology-assigned range. */
static ErrorCode instance_topic(ProtothreadContext *ctx, uint16_t topic, uint16_t *actual)
{
    *actual = topic;
    if (ctx->device == VM_NO_DEVICE)
    {
        return ERR_OK;
    }
    uint16_t ordinal = 0;

    for (unsigned i = 0; i < package.nTopics; ++i)
    {
        const uint8_t *e = package.topics + i * TOPIC_ENTRY;
        if (rd16(e + 6) != ctx->chapter)
        {
            continue;
        }
        if (rd16(e) == topic)
        {
            return device_registry_topic(ptOf(ctx), ordinal, actual);
        }
        ++ordinal;
    }
    return ERR_OK; /* Reads of other declared topics retain their network id. */
}

/* A failed attempt has not executed the syscall. Keep arguments and its PC. */
static ErrorCode publishResult(ProtothreadContext *ctx, TurnResult *result, ErrorCode err,
                               uint8_t args)
{
#if defined(SBB_EXPERIMENT_VM_BUS_RETRY) && SBB_EXPERIMENT_VM_BUS_RETRY
    uint32_t bit = UINT32_C(1) << ptOf(ctx);
    if (err == HAL_BUSY)
    {
        ctx->pc -= 3;
        vm_bus_retry_mask |= bit;
        *result = TURN_READY;
        return ERR_OK;
    }
    vm_bus_retry_mask &= ~bit;
#else
    (void)result;
#endif
    if (err == ERR_OK)
    {
        ctx->sp -= args;
    }
    return err;
}
#if defined(SBB_EXPERIMENT_VM_BUS_RETRY) && SBB_EXPERIMENT_VM_BUS_RETRY
#define VM_BUS_PUBLISH internal_bus_try_publish
#else
#define VM_BUS_PUBLISH internal_bus_publish
#endif

#if defined(SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN) && SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN
/* Bus admission is a bounded HAL query, not VM work under the bus mutex. */
static uint8_t publicationAdmitted(void)
{
    return !hal_deadline_pending();
}
#endif
/* Check admission before committing a publication. A deferred attempt must
 * preserve its arguments and continuation so a retry cannot duplicate data. */
static ErrorCode publishRequest(ProtothreadContext *ctx, TurnResult *result, uint16_t target,
                                const uint8_t *value, uint8_t len, uint8_t args)
{
#if defined(SBB_EXPERIMENT_PUBLISH_PENDING_DEADLINE) && SBB_EXPERIMENT_PUBLISH_PENDING_DEADLINE
    /* No bus effect yet: let the existing R2 checkpoint serve the deadline,
     * then retry this exact instruction with its arguments still intact. */
    if (hal_deadline_pending())
    {
        return publishResult(ctx, result, HAL_BUSY, args);
    }
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    ErrorCode accepted = runtime_services_publish_submit(
        ptOf(ctx), interpreter_program_epoch(), ctx->pc, target, value, len, args);
    if (accepted != HAL_NOT_SUPPORTED)
    {
        if (accepted == ERR_OK)
        {
            vm_bus_retry_mask |= UINT32_C(1) << ptOf(ctx);
            ctx->wait_reason = WAIT_PUBLICATION;
            ctx->wake_us = UINT64_MAX;
            *result = TURN_WAITING;
            return ERR_OK; /* PC already denotes continuation. */
        }
        return publishResult(ctx, result, accepted, args);
    }
#endif
#if defined(SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN) && SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN
    return publishResult(ctx,
                         result,
                         internal_bus_try_publish_prepared(
                             target, OWNER_PROTOTHREAD(ptOf(ctx)), value, len, publicationAdmitted),
                         args);
#else
    return publishResult(
        ctx, result, VM_BUS_PUBLISH(target, OWNER_PROTOTHREAD(ptOf(ctx)), value, len), args);
#endif
}

/* Backlog: VM-05. publish(topic, value i or f). */
ErrorCode svc_publish(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    const uint32_t topic = ARG(ctx, 2, 0);
    LIGHT_SPAN(501);
    ErrorCode err = check_owner(ctx, topic);
    uint16_t target = (uint16_t)topic;
    LIGHT_SPAN(502);
    if (err == ERR_OK)
    {
        err = instance_topic(ctx, (uint16_t)topic, &target);
    }
    if (err != ERR_OK)
    {
        return err;
    }
    uint8_t bytes[4];
    const uint32_t value = ARG(ctx, 2, 1);
    memcpy(bytes, &value, sizeof bytes); /* little-endian target */
    LIGHT_SPAN(503);
    err = publishRequest(ctx, result, target, bytes, 4, 2);
    LIGHT_SPAN(504);
    return err;
}

ErrorCode interpreter_owned_topic(ProtothreadContext *ctx, uint32_t topic, uint16_t *target)
{
    ErrorCode err = check_owner(ctx, topic);
    if (err == ERR_OK)
    {
        return instance_topic(ctx, (uint16_t)topic, target);
    }
    else
    {
        return err;
    }
}

/* Backlog: VM-05. publish_bytes(topic, buf, i len <= 8). */
ErrorCode svc_publish_bytes(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    const uint32_t topic = ARG(ctx, 3, 0);
    const uint32_t ref = ARG(ctx, 3, 1);
    const uint32_t len = ARG(ctx, 3, 2);
    ErrorCode err = check_owner(ctx, topic);
    uint16_t target = (uint16_t)topic;
    if (err == ERR_OK)
    {
        err = instance_topic(ctx, (uint16_t)topic, &target);
    }
    if (err != ERR_OK)
    {
        return err;
    }
    if (ref >= package.nBuffers || len == 0 || len > 8 || len > buffers[ref].size)
    {
        return VM_INVALID_ARGUMENT;
    }
    return publishRequest(ctx, result, target, buffers[ref].data, (uint8_t)len, 3);
}

/* Backlog: VM-05. read(topic) -> value, i quality. */
ErrorCode svc_read(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    const uint32_t topic = ARG(ctx, 1, 0);
    uint16_t owner;
    if (topic > 0xFFFFu || (!topicInPackage((uint16_t)topic, &owner) &&
                            !subscriptionDeclared((uint16_t)topic, ctx->chapter)))
    {
        return IO_NOT_DECLARED;
    }
    uint8_t value[8] = {0};
    uint8_t len;
    uint64_t when;
    Quality quality;
    uint16_t target;
    ErrorCode err = instance_topic(ctx, (uint16_t)topic, &target);
    if (err == ERR_OK)
    {
        err = internal_bus_read(target, value, &len, &when, &quality);
    }
    if (err != ERR_OK)
    {
        return err;
    }
    uint32_t cell;
    memcpy(&cell, value, sizeof cell);
    ctx->sp -= 1;
    (void)push(ctx, cell);
    return push(ctx, (uint32_t)quality);
}

/* Backlog: VM-05. wait_topic(topic, i timeout_ms) -> value, i status at
 * wake-up (SCH-02 fills result[]). timeout 0 = no timeout (Q-WAITTOPIC). */
ErrorCode svc_wait_topic(ProtothreadContext *ctx, TurnResult *result)
{
    const uint32_t topic = ARG(ctx, 2, 0);
    const int32_t timeout_ms = (int32_t)ARG(ctx, 2, 1);
    if (topic > 0xFFFFu || !subscriptionDeclared((uint16_t)topic, ctx->chapter))
    {
        return IO_NOT_DECLARED;
    }
    if (timeout_ms < 0)
    {
        return VM_INVALID_ARGUMENT;
    }
    uint8_t local;
    uint8_t subscriber;
    uint16_t target;
    ErrorCode err = instance_topic(ctx, (uint16_t)topic, &target);
    if (err == ERR_OK)
    {
        err = internal_bus_find(target, &local);
    }
    if (err == ERR_OK)
    {
        err = subscriberOf(ctx, &subscriber);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_ensure_subscribed(target, subscriber);
    }
    if (err != ERR_OK)
    {
        return err;
    }
    ctx->sp -= 2;
    ctx->wait_reason = WAIT_TOPIC;
    ctx->wait_topic = local;
    if (timeout_ms == 0)
    {
        ctx->wake_us = UINT64_MAX;
    }
    else
    {
        ctx->wake_us = hal_time_us() + (uint64_t)timeout_ms * 1000u;
    }
    ctx->result_count = 2;
    *result = TURN_WAITING;
    return ERR_OK;
}

/* Backlog: VM-05. set_filter(topic, f deadband, i max Hz, f threshold or NaN). */
ErrorCode svc_set_filter(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    const uint32_t topic = ARG(ctx, 4, 0);
    float deadband;
    float threshold;
    const uint32_t d = ARG(ctx, 4, 1);
    const uint32_t t = ARG(ctx, 4, 3);
    memcpy(&deadband, &d, sizeof deadband);
    memcpy(&threshold, &t, sizeof threshold);
    const int32_t hz = (int32_t)ARG(ctx, 4, 2);
    if (topic > 0xFFFFu || !subscriptionDeclared((uint16_t)topic, ctx->chapter))
    {
        return IO_NOT_DECLARED;
    }
    if (hz < 0 || !(deadband >= 0.0f))
    {
        return VM_INVALID_ARGUMENT;
    }
    uint32_t selectedMinIntervalUs;
    if (hz > 0)
    {
        selectedMinIntervalUs = 1000000u / (uint32_t)hz;
    }
    else
    {
        selectedMinIntervalUs = 0u;
    }
    float selectedThreshold;
    if (isnan(threshold))
    {
        selectedThreshold = 0.0f;
    }
    else
    {
        selectedThreshold = threshold;
    }
    const SubscribeFilter filter = {
        .deadband = deadband,
        .min_interval_us = selectedMinIntervalUs,
        .threshold = selectedThreshold,
        .has_threshold = (unsigned int)(isnan(threshold) == 0),
    };
    uint8_t subscriber;
    uint16_t target;
    ErrorCode err = instance_topic(ctx, (uint16_t)topic, &target);
    if (err == ERR_OK)
    {
        err = subscriberOf(ctx, &subscriber);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_subscribe(target, subscriber, &filter);
    }
    if (err == ERR_OK)
    {
        ctx->sp -= 4;
    }
    return err;
}

/* Backlog: SCH-02. Subscriber identities remain private to the interpreter. */
ErrorCode interpreter_take_topic(uint8_t pt, uint32_t *value)
{
    if (pt >= context_count || value == NULL)
    {
        return SYS_INVALID_VALUE;
    }
    if (pt_subscriber[pt] == NO_SUBSCRIBER)
    {
        return BUS_EMPTY;
    }
    Event event;
    ErrorCode err = internal_bus_take_delivery(pt_subscriber[pt], contexts[pt].wait_topic, &event);
    if (err == ERR_OK)
    {
        *value = 0;
        size_t selectedLength;
        if (event.len < 4)
        {
            selectedLength = event.len;
        }
        else
        {
            selectedLength = 4;
        }
        memcpy(value, event.data, selectedLength);
    }
    return err;
}
