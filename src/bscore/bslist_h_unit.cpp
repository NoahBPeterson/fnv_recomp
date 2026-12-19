
#include "bslist.inl"

// Audio queues, menu maps and the TES form list all use this one pool.
// It can't require the game form loader just to return a list node.
#include "fnv_native_pointer_pool.inl"
