/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>
#include <zephyr/init.h>
#include <pb_encode.h>
#include <zmk/studio/custom.h>

ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER(first, zmk_custom_CallResponse)
ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER(second, zmk_custom_CallResponse)
ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER(large, zmk_custom_CallRequest)

static bool encode(const zmk_custom_CallResponse *response, uint8_t expected_index) {
    uint8_t wire[4];
    pb_ostream_t stream = pb_ostream_from_buffer(wire, sizeof(wire));
    const uint8_t expected[] = {0x12, 2, 0x08, expected_index};
    size_t size;
    return pb_get_encoded_size(&size, zmk_custom_CallResponse_fields, response) &&
           size == sizeof(expected) &&
           pb_encode(&stream, zmk_custom_CallResponse_fields, response) &&
           stream.bytes_written == size && !memcmp(wire, expected, size);
}

static int test_responses(void) {
    zmk_custom_CallResponse a = zmk_custom_CallResponse_init_zero;
    zmk_custom_CallResponse b = zmk_custom_CallResponse_init_zero;
    zmk_custom_CallResponse c = zmk_custom_CallResponse_init_zero;
    zmk_custom_CallResponse *first =
        ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER_ALLOCATE(first, &a.payload);
    first->subsystem_index = 1;
    __ASSERT_NO_MSG(encode(&a, 1) && encode(&a, 1));

    zmk_custom_CallRequest *large =
        ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER_ALLOCATE(large, &c.payload);
    large->subsystem_index = 3;
    __ASSERT_NO_MSG(encode(&a, 1) && encode(&c, 3));

    zmk_custom_CallResponse *second =
        ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER_ALLOCATE(second, &b.payload);
    __ASSERT_NO_MSG(first == second && second->subsystem_index == 0);
    second->subsystem_index = 2;
    size_t size;
    __ASSERT_NO_MSG(!pb_get_encoded_size(&size, zmk_custom_CallResponse_fields, &a));
    __ASSERT_NO_MSG(encode(&b, 2) && encode(&c, 3));
    printk("PASS: shared custom responses\n");
    return 0;
}
SYS_INIT(test_responses, APPLICATION, 99);
