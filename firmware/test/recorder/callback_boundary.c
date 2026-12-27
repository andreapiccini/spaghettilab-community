/* Compile the exact production recorder in this test's link, exposing only a
 * callback adapter for serial/generation boundary inputs. Normal recorder tests
 * still use the real Bus/Flow paths. No production hook or state setter. */
#include "../../middleware/meter/recorder.c"

void recorderTestObservation(uint8_t local, const Event *event,
                             const PublishObservation *observation)
{
    published(local, event, observation);
}
