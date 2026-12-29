# An off-grid, diy solar charging system



_Project Motivation:_ 

Marcus Horenstein (project author) is a freshman electrical engineering student @Purdue University pursuing a career in power generation/transmission or embedded systems. This independent project is a learning experience for both fields.

_Project Overview:_ 
- A logger reads serial output from a victron mppt, stores the data in an sql db file.
- A relay controller opens or closes the relay based on the most recent battery data. The load is a ==65W== Honeywell fan that provides temp regulation. At 13.55V, relay is closed. At 12.3V, relay is opened.
- A grapher reads the db file and creates graphs for data analysis.
- Logger is in C, controller and grapher are in python. 

_Project Materials:_ 
- Compute: Raspberry Pi 5
- Solar Energy: Renogy 100W Solar Panel
- Battery: ==batt_info_here==
- Max Power Point Tracker: Victron Blue Solar MPPT
- Relay: SB Components Pi Relay HAT
- Inverter: ==inverter_info_here==
- Wiring: 10 AWG PV wire w/ mc4 connectors; 14 AWG Wire
- Container: <mark>40</mark> Gallon Heavy Duty Waterproof Storage Container (holes drilled in bottom for ventalation and wiring)
- Solar Panel Mount: 4 cinder blocks, 4 2-by-4s

_Schematic:_
<img width="1984" height="930" alt="Screenshot 2026-12-25 205818" src="https://github.com/user-attachments/assets/d36bc549-cb8f-40a7-b5a3-09050c355a2a" />

