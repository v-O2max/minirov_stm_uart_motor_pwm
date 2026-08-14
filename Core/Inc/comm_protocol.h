#ifndef __COMM_PROTOCOL_H
#define __COMM_PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#define COMM_HEADER_BYTE1     0xAA
#define COMM_HEADER_BYTE2     0xBB

#define MSG_ID_TELEMETRY      0x01
#define MSG_ID_MOTOR_CMD      0x10

#define RING_BUFFER_SIZE      256

#pragma pack(push, 1)

typedef struct {
    uint8_t header1;      // 0xAA
    uint8_t header2;      // 0xBB
    uint8_t payload_len;  // Payload boyutu (Bayt)
    uint8_t msg_id;       // Mesaj ID (0x01 veya 0x10)
} Comm_Header_t;

typedef struct {
    float imu_ax, imu_ay, imu_az;   // İvme (g veya m/s^2)[cite: 1]
    float imu_gx, imu_gy, imu_gz;   // Jiroskop (°/s veya rad/s)[cite: 1]
    float mag_x, mag_y, mag_z;      // Manyetometre (uT)[cite: 1]
    float pressure_pascal;          // Basınç (Pascal)[cite: 1]
    float depth_m;                  // Derinlik (Metre)[cite: 1]
    float water_temp_c;             // Su Sıcaklığı (°C)[cite: 1]
    float esc_voltage;              // Batarya Gerilimi (V)[cite: 1]
    float esc_current;              // Akım (A)[cite: 1]
    uint32_t esc_erpm[6];           // ESC Motor RPM Hızları[cite: 1]
    uint8_t esc_temp;               // ESC Sıcaklığı (°C)[cite: 1]
    uint8_t is_armed;               // Arm Durumu (1/0)[cite: 1]
} Telemetry_Payload_t;

typedef struct {
    uint8_t arm_cmd;                // 1 = Armed, 0 = Disarmed
    float thruster_cmds[6];         // Motor komutları [-1.0, 1.0] (Mini ROV ilk 4'ünü kullanır)
} MotorCmd_Payload_t;

typedef struct {
    Comm_Header_t header;
    Telemetry_Payload_t payload;
    uint8_t checksum;
} Packet_Telemetry_t;

typedef struct {
    Comm_Header_t header;
    MotorCmd_Payload_t payload;
    uint8_t checksum;
} Packet_MotorCmd_t;

#pragma pack(pop)

typedef struct {
    uint8_t buffer[RING_BUFFER_SIZE];
    uint16_t head;
    uint16_t tail;
} RingBuffer_t;

// Prototipler
uint8_t Comm_CalculateChecksum(const uint8_t *data, uint16_t len);
void Comm_RxRingBuffer_Push(uint8_t data);
void Comm_RxRingBuffer_PushBlock(const uint8_t *data, uint16_t len);
bool Comm_ParseIncoming(MotorCmd_Payload_t *motor_cmd);
void Comm_BuildTelemetryPacket(const Telemetry_Payload_t *telem, uint8_t *out_buf, uint16_t *out_len);

#ifdef __cplusplus
}
#endif

#endif /* __COMM_PROTOCOL_H */
