/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/init.h>
#include <zmk/studio/custom.h>

/* Put the larger type first in the same translation unit as a smaller one. */
ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER(large, zmk_custom_CallRequest)
ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER(small, zmk_custom_CallResponse)

extern const size_t zmk_rpc_shared_response_size;
static struct zmk_rpc_custom_subsystem_meta meta = {.security = ZMK_STUDIO_RPC_HANDLER_UNSECURED};
ZMK_RPC_CUSTOM_SUBSYSTEM(test, &meta, check_storage)

static bool check_storage(const zmk_custom_CallRequest *req, pb_callback_t *res) {
    BUILD_ASSERT(sizeof(zmk_custom_CallRequest) > sizeof(zmk_custom_CallResponse));
    if (zmk_rpc_shared_response_size != sizeof(zmk_custom_CallRequest) ||
        zmk_rpc_custom_shared_storage(zmk_rpc_shared_response_size + 1).data) {
        return false;
    }

    void *large = ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER_ALLOCATE(large, res);
    void *small = ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER_ALLOCATE(small, res);
    if (!large || large != small) {
        return false;
    }
    printk("PASS: automatic response size\n");
    return true;
}

/* Dispatch a custom call to subsystem zero on the Studio RPC thread. */
static int send_request(void) {
    const uint8_t frame[] = {0xab, 0xa2, 0x06, 2, 0x12, 0, 0xad};
    ring_buf_put(zmk_rpc_get_rx_buf(), frame, sizeof(frame));
    zmk_rpc_rx_notify();
    return 0;
}
SYS_INIT(send_request, APPLICATION, 99);
