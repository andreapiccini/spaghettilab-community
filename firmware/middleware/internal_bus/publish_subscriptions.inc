/* Same locked subscription delivery in both placement variants. */
#if defined(SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS) && SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS
for (unsigned i = activeSubscriptionNext(0); i < INTERNAL_BUS_SUBSCRIPTIONS;
     i = activeSubscriptionNext(i + 1u))
{
#elif defined(SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX) && SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX
for (unsigned i = subscriptionHead[local]; i != SUBSCRIPTION_NONE; i = subscriptionNext[i])
{
#else
for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIPTIONS; i++)
{
#endif
#include "publish_subscription_body.inc"
}
