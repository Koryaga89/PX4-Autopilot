# Radar guidance command received via MAVLink
# Two types of commands are supported:
#   Type 1: climb_rate + azimuth + distance
#   Type 2: pitch + azimuth

uint64 timestamp                # time since system start (microseconds)

float32 climb_rate              # desired climb rate [m/s]
float32 azimuth                 # desired azimuth heading [rad]
float32 distance                # distance to target [m]
float32 pitch                   # desired pitch angle [rad]

uint64 timestamp_climb_rate     # timestamp of last type 1 message (climb_rate/azimuth/distance)
uint64 timestamp_pitch          # timestamp of last type 2 message (pitch/azimuth)
