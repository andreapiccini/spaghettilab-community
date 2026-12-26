/* One canonical subscription delivery, inside either ordered traversal. */
#if defined(SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM) && SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM
            if(subscription_topic_key[i]!=(uint16_t)(local+1u))continue;
#endif
#if (defined(SBB_EXPERIMENT_BUS_TABLE_SNAPSHOT) && SBB_EXPERIMENT_BUS_TABLE_SNAPSHOT) || defined(BUS_SCAN_HELPER_LOCAL)
            Subscription *s = &BUS_SCAN_SUBSCRIPTIONS[i];
#else
            Subscription *s = &subscriptions[i];
#endif
            if (!s->used || s->topic != local) {
                continue;
            }
            if (!filter_pass(s, topic)) {
                continue;
            }
#if (defined(SBB_EXPERIMENT_BUS_TABLE_SNAPSHOT) && SBB_EXPERIMENT_BUS_TABLE_SNAPSHOT) || defined(BUS_SCAN_HELPER_LOCAL)
            Subscriber *sub = &BUS_SCAN_SUBSCRIBERS[s->subscriber];
#else
            Subscriber *sub = &subscribers[s->subscriber];
#endif
            if (sub->kind == SUBSCRIBER_SYSTEM_ACTION) {
                if(sub->observer)observers[observer_count++]=sub->observer;
                else actions[action_count++] = sub->action;
                continue;
            }
            if (topic->kind == TOPIC_KIND_EVENT) {
                if (enqueue(sub, &event)) {
                    overflow |= 1ull << s->subscriber;
                }
            } else {
                s->changed = 1;
            }
            to_wake |= 1ull << s->subscriber;
