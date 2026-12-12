# JG-21264R car control

Terms for the reused RC board, its motor channels and the wheel drive.

## Language

**Drive channel**:
One independently controlled motor output pair on the original RC board. M1–M4 name drive channels; left and right are separate wheel assignments.
_Avoid_: Using a channel number to imply a chassis position.

**Wheel side**:
Left or right as viewed from behind the car, facing its forward direction.

**RC supply voltage**:
The voltage across the RC board's battery input terminals.
_Avoid_: Motor voltage when referring to the board's supply.

**Motor output voltage**:
The voltage between the two output terminals of a drive channel, whose polarity determines the requested motor direction.

**Unloaded output reading**:
A voltage measurement across a drive channel's output with its motor disconnected.

**Wheel reduction**:
A mechanical drive ratio in which the motor makes more revolutions than the wheel. The reduction ratio is motor revolutions divided by wheel revolutions.
_Avoid_: Extra gear when the intended meaning is increased reduction.

**Direct wheel drive**:
A wheel attached to its motor shaft without an intervening reduction stage.

**Ground speed**:
The car's travel speed over the floor, distinct from the rotational speed of a lifted wheel.
