 #include "comm_protocol.h"
#include <string.h>

static RingBuffer_t rx_ring_buffer = { .head = 0, .tail = 0 };

uint8_t Comm_CalculateChecksum(const uint8_t *data, uint16_t len)
{
    uint8_t checksum = 0;
    for (uint16_t i = 0; i < len; i++) {
        checksum += data[i];
    }
    return checksum;
}

void Comm_RxRingBuffer_Push(uint8_t data)
{
    uint16_t next_head = (rx_ring_buffer.head + 1) % RING_BUFFER_SIZE;
    if (next_head != rx_ring_buffer.tail) {
        rx_ring_buffer.buffer[rx_ring_buffer.head] = data;
        rx_ring_buffer.head = next_head;
    }
}

// UART DMA'den toplu gelen baytları dairesel tampona basan yardımcı fonksiyon
void Comm_RxRingBuffer_PushBlock(const uint8_t *data, uint16_t len)
{
    for (uint16_t i = 0; i < len; i++) {
        Comm_RxRingBuffer_Push(data[i]);
    }
}

static uint16_t RingBuffer_Available(void)
{
    if (rx_ring_buffer.head >= rx_ring_buffer.tail) {
        return rx_ring_buffer.head - rx_ring_buffer.tail;
    }
    return RING_BUFFER_SIZE - rx_ring_buffer.tail + rx_ring_buffer.head;
}

static uint8_t RingBuffer_Peek(uint16_t offset)
{
    uint16_t idx = (rx_ring_buffer.tail + offset) % RING_BUFFER_SIZE;
    return rx_ring_buffer.buffer[idx];
}

static void RingBuffer_Pop(uint16_t count)
{
    rx_ring_buffer.tail = (rx_ring_buffer.tail + count) % RING_BUFFER_SIZE;
}

bool Comm_ParseIncoming(MotorCmd_Payload_t *motor_cmd)
{
    uint16_t expected_packet_len = 30; // 4 (header) + 25 (payload) + 1 (checksum)
    uint16_t avail = RingBuffer_Available();

    while (avail >= expected_packet_len) {
        // Başlık eşleşmesi (0xAA 0xBB)
        if (RingBuffer_Peek(0) == COMM_HEADER_BYTE1 && RingBuffer_Peek(1) == COMM_HEADER_BYTE2) {
            uint8_t payload_len = RingBuffer_Peek(2);
            uint8_t msg_id = RingBuffer_Peek(3);

            if (msg_id == MSG_ID_MOTOR_CMD && payload_len == 25) {
                uint8_t buf[30];
                for (uint16_t i = 0; i < 30; i++) {
                    buf[i] = RingBuffer_Peek(i);
                }

                // 8-bit Checksum doğrulama
                uint8_t calc_checksum = Comm_CalculateChecksum(buf, 29);
                if (calc_checksum == buf[29]) {
                    if (motor_cmd != NULL) {
                        motor_cmd->arm_cmd = buf[4];
                        memcpy(motor_cmd->thruster_cmds, &buf[5], 24);
                    }
                    RingBuffer_Pop(30); // Doğrulanan paketi tampondan sil
                    return true;
                }
            }
        }
        RingBuffer_Pop(1); // Eşleşme yoksa 1 byte kaydır ve tekrar ara
        avail = RingBuffer_Available();
    }

    return false;
}

void Comm_BuildTelemetryPacket(const Telemetry_Payload_t *telem, uint8_t *out_buf, uint16_t *out_len)
{
    if (telem == NULL || out_buf == NULL || out_len == NULL) return;

    Packet_Telemetry_t packet;
    packet.header.header1 = COMM_HEADER_BYTE1;
    packet.header.header2 = COMM_HEADER_BYTE2;
    packet.header.payload_len = sizeof(Telemetry_Payload_t);
    packet.header.msg_id = MSG_ID_TELEMETRY;
    packet.payload = *telem;

    uint16_t packet_size_without_checksum = sizeof(Comm_Header_t) + sizeof(Telemetry_Payload_t);
    packet.checksum = Comm_CalculateChecksum((uint8_t *)&packet, packet_size_without_checksum);

    uint16_t total_len = sizeof(Packet_Telemetry_t);
    memcpy(out_buf, &packet, total_len);
    *out_len = total_len;
}
