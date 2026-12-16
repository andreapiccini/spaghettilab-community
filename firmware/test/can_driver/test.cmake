# Execute the actual ESP CAN implementation with a deterministic SDK boundary.
# This is not an interrupt concurrency, arbitration or physical timing proof.
target_include_directories(test_can_driver BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fake)
