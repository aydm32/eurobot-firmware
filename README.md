# Eurobot 2027: The Legend of Camelot

Our robots for Eurobot 2027: **Arthur**, the main robot, and his **Knights** (SIMAs).

## The plan

1. **Arthur** collects stones, builds the castle and finishes inside it.
2. From second 85 the **Knights** attack:
   - **holders** reach the opposing moats and stay there,
   - **shooters** launch balls into the opposing castle,
   - a **toucher** touches an opposing SIMA.
3. The match ends at 100 s.

## Architecture

```mermaid
flowchart LR
    B[Camera beacon] --> PC[PC: fusion, map, planner]
    PC <--> D[Dongle]
    D <-->|radio| A[Arthur: Pi + MCU]
    D <-->|radio| K[Knights: ESP32-S3 mini]
```

Each Knight has an IMU, ToF, and maybe encoders. The camera position is fused with the IMU.

## Repository

| Path | Content |
| --- | --- |
| `firmware/Arthur` | Main robot: `mcu` and `pi` |
| `firmware/Knights` | SIMA firmware (ESP-IDF), one file per role |
| `firmware/common/components` | Shared code: protocol, comms, config, IMU, motors, SIMA logic |
| `firmware/Beacons`, `firmware/dongle` | Beacon firmware and PC radio link |
| `tools` | PC side: bridge, fusion, map, planner, viewer |
| `hardware` | Electronics and mechanics |
| `sim` | Gazebo + ROS 2 simulation in Docker |
| `docs` | Rules, table drawings, `parameters.md` |

## Progress

- [x] Repository structure
- [x] Simulation startup (GAZEBO + ROS2)
- [x] Knights: empty project builds (ESP-IDF), Target: ESP32-S3
- [x] Motor control HAL (MCPWM)
- [x] Wifi (ESP-NOW) components/comms/
- [x] CRC16 error checking
- [x] Protocol Architecture
- [x] dongle firmware
- [x] build PC -> dongle pipeline
- [x] build PC -> dongle -> robot chain
- [x] Python wrapper to the system subsystems (tools/bridge/ )
- [x] Tests over the network
- [ ] Integrate the implemented system with simulation
- [ ] IMU HAL (MPU6500, IMC42688-p)
- [ ] Encoders HAL
- [ ] Tasks design and time budget (FreeRTOS)
- [ ] Roles functions (waiting hardware to be ready)
- [ ] Estimators
- [ ] Control loop
- [ ] Navigation algorithm
- [ ] Making scenarios

## Rules

The official PDFs in `docs/` take priority over anything written here. Check for newer versions on [eurobot.org](https://www.eurobot.org/).
The rest of documents in `docs/` will be data sheets, technical documents, and images.
