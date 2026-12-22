#pragma once
#include <stddef.h>
#include <stdint.h>

#define PROTO_TEAM_ID 0xA7 // packets with another team byte are dropped

typedef enum {
  MSG_PING = 1,
  MSG_PONG = 2,
  MSG_CMD = 10,
  MSG_ACK = 11,
  MSG_TELEMETRY = 12,
} msg_type_t;

//=========== subsystem IDs ====================
typedef enum {
  SUBSYS_LED = 1,
  SUBSYS_MOTOR = 2,
  SUBSYS_IMU = 3,
  SUBSYS_ESTOP = 4,
  SUBSYS_NODE = 4,
} subsys_t;
// ============ Commands IDs ======================
typedef enum {
  LED_CMD_SET = 1, /* args: led_set_args_t */
} led_cmd_t;

typedef enum {
  MOTOR_CMD_SET = 1,   /* args: motor_set_args_t  */
  MOTOR_CMD_STOP = 2,  /* args: none              */
  MOTOR_CMD_ESTOP = 3, /* args: none              */
} motor_cmd_t;

typedef enum {
  IMU_CMD_READ = 1,       /* args: none; reply is MSG_TELEMETRY */
  IMU_CMD_STREAM_ON = 2,  /* args: imu_stream_on_args_t         */
  IMU_CMD_STREAM_OFF = 3, /* args: none                         */
} imu_cmd_t;

typedef enum {
  ESTOP_CMD_ASSERT = 1,
  ESTOP_CMD_RELEASE = 2,
} estop_cmd_t;
// ============== Node status Ids =============
typedef enum {
  NODE_STATUS_BATTERY = 1, /* args: uint16_t millivolts       */
  NODE_STATUS_MODE = 2,    /* args: uint8_t (0=idle,1=run,2=fault) */
  NODE_STATUS_ERRORS = 3,  /* args: uint8_t bitfield           */
} node_status_t;

//============= MSG_TELEMETRY payload header ===========================*/
typedef struct __attribute__((packed)) {
  uint8_t subsys;  /* subsys_t                */
  uint8_t data_id; /* stream_id or status_id  */
} tlm_hdr_t;       /* 2 bytes */

// ================= Wire header ======================
typedef struct __attribute__((packed)) {
  uint8_t team;
  uint8_t type;
  uint8_t src; // robot ID
  uint8_t len; // payload length
  uint16_t seq;
} proto_hdr_t; // 6 bytes; on the wire: header + payload + crc16

// returns the frame length, or -1 if the buffer is too small
int proto_pack(uint8_t *out, size_t out_max, uint8_t type, uint8_t src,
               uint16_t seq, const void *payload, uint8_t len);

// returns 0 if OK, <0 if the frame is bad (size, team, length, CRC)
int proto_unpack(const uint8_t *in, size_t n, proto_hdr_t *hdr,
                 const uint8_t **payload);
