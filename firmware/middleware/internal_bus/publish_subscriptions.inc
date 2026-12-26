/* Same locked subscription delivery in both placement variants. */
#if defined(SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS) && SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS
        for(unsigned i=active_subscription_next(0);i<INTERNAL_BUS_SUBSCRIPTIONS;i=active_subscription_next(i+1u)) {
#elif defined(SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX) && SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX
        for(unsigned i=subscription_head[local];i!=SUBSCRIPTION_NONE;i=subscription_next[i]) {
#else
        for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIPTIONS; i++) {
#endif
#include "publish_subscription_body.inc"
        }
