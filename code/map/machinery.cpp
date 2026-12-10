#include "map/machinery.h"

#include "raymath.h"

#include <vector>

const Color BOX = { 150, 110,  60, 255 };
const Color STEEL = { 110, 115, 125, 255 };
const Color SHELF = {  70,  90, 140, 255 };
const Color DANGER = { 190,  70,  50, 255 };
const Color WALL = {  85,  90, 100, 255 };
const Color BAY = { 200, 170,  60, 255 };

const std::vector<MachineryDef> SCENARIOS[Machinery::SCENARIO_COUNT] = {
    {
        { -80.0f + 10.0f / 2, 0.0f, -30.0f + 20.0f / 2, 10.0f, 20.0f, 7.0f, BOX }, 

        { -70.0f, 0.0f, 20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -60.0f, 0.0f, 20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -50.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -50.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   -40.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   -40.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -30.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -30.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -20.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -20.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  -10.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  -10.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   0.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   0.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   10.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   10.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  20.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  20.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  30.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  30.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   40.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {    40.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  50.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  50.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  60.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  60.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  70.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  70.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },                
    }, // level 0

    {
        { -80.0f + 10.0f / 2, 0.0f, -30.0f + 20.0f / 2, 10.0f, 20.0f, 7.0f, BOX }, 

        { -70.0f, 0.0f, 20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -60.0f, 0.0f, 20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -50.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -50.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   -40.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   -40.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -30.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -30.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -20.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -20.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  -10.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  -10.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   0.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   0.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   10.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   10.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  20.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  20.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  30.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  30.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   40.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {    40.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  50.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  50.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  60.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  60.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  70.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  70.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },

        {   0.0f, 9.5f, -20.0f, 160.0f, 2.5f, 1.0f, STEEL },
        {   0.0f, 9.5f,  20.0f, 160.0f, 2.5f, 1.0f, STEEL },

    }, // level 1

    {
        { -80.0f + 10.0f / 2, 0.0f, -30.0f + 20.0f / 2, 10.0f, 20.0f, 7.0f, BOX }, 

        { -70.0f, 0.0f, 20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -60.0f, 0.0f, 20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -50.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -50.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   -40.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   -40.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -20.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -20.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  -10.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  -10.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   10.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   10.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  20.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  20.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  30.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  30.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  50.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  50.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  60.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  60.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  70.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  70.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },

        {   0.0f, 9.5f, -20.0f, 160.0f, 2.5f, 1.0f, STEEL },
        {   0.0f, 9.5f,  20.0f, 160.0f, 2.5f, 1.0f, STEEL },

        {   0.0f, 0.0f, -17.5f, 1.5f, 25.0f, 12.0f, STEEL },
        {   0.0f, 0.0f,  17.5f, 1.5f, 25.0f, 12.0f, STEEL },
        {   0.0f, 8.0f,   0.0f, 1.5f,  10.0f, 10.0f, STEEL },

        { -30.0f, 0.0f, -27.0f, 1.5f,  6.0f, 12.0f, STEEL },
        { -30.0f, 5.0f, -20.0f, 1.5f,  8.0f,  7.0f, STEEL },
        { -30.0f, 0.0f,   0.0f, 1.5f, 32.0f, 12.0f, STEEL },
        { -30.0f, 0.0f,  20.0f, 1.5f,  8.0f,  4.0f, STEEL },
        { -30.0f, 9.0f,  20.0f, 1.5f,  8.0f,  3.0f, STEEL },
        { -30.0f, 0.0f,  27.0f, 1.5f,  6.0f, 12.0f, STEEL },

        {  40.0f, 0.0f, -27.0f, 1.5f,  6.0f, 12.0f, STEEL },
        {  40.0f, 0.0f, -20.0f, 1.5f,  8.0f,  4.0f, STEEL },
        {  40.0f, 9.0f, -20.0f, 1.5f,  8.0f,  3.0f, STEEL },
        {  40.0f, 0.0f,   0.0f, 1.5f, 32.0f, 12.0f, STEEL },
        {  40.0f, 5.0f,  20.0f, 1.5f,  8.0f,  7.0f, STEEL },
        {  40.0f, 0.0f,  27.0f, 1.5f,  6.0f, 12.0f, STEEL },
    }, // level 2

    {
        { 10.0f, 0.0f, -11.5f, 1.0f, 17.0f, 12.0f, DANGER },
        { 10.0f, 0.0f,  11.5f, 1.0f, 17.0f, 12.0f, DANGER },
        { 10.0f, 0.0f,   0.0f, 1.0f,  6.0f,  3.0f, DANGER },
        { 10.0f, 7.0f,   0.0f, 1.0f,  6.0f,  5.0f, DANGER },
    }, // level 3 - acoustics intro: red wall, no machines

    {
        { -80.0f + 10.0f / 2, 0.0f, -30.0f + 20.0f / 2, 10.0f, 20.0f, 7.0f, BOX },

        { -70.0f, 0.0f, 20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -60.0f, 0.0f, 20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -50.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -50.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   -40.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   -40.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -30.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -30.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -20.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -20.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  -10.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  -10.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   10.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   10.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  20.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  20.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  30.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  30.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   40.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {    40.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  50.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  50.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  60.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  60.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  70.0f, 0.0f, -20.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  70.0f, 0.0f,  20.0f, 1.5f, 1.5f, 12.0f, STEEL },

        {   0.0f, 9.5f, -20.0f, 160.0f, 2.5f, 1.0f, STEEL },
        {   0.0f, 9.5f,  20.0f, 160.0f, 2.5f, 1.0f, STEEL },

        {   0.0f, 0.0f, -17.5f, 1.5f, 25.0f, 12.0f, STEEL },
        {   0.0f, 0.0f,  17.5f, 1.5f, 25.0f, 12.0f, STEEL },
        {   0.0f, 8.0f,   0.0f, 1.5f,  10.0f, 10.0f, STEEL },
    }, // level 4 - level 2 + machines (MACHINES[4])

    {
        { -30.0f, 0.0f, -17.5f, 0.8f, 25.0f, 12.0f, WALL },
        { -30.0f, 0.0f,  17.5f, 0.8f, 25.0f, 12.0f, WALL },
        {  30.0f, 0.0f, -17.5f, 0.8f, 25.0f, 12.0f, WALL },
        {  30.0f, 0.0f,  17.5f, 0.8f, 25.0f, 12.0f, WALL },

        { -45.0f, 9.8f,   0.0f, 0.6f, 44.0f, 0.6f, STEEL },  
        { -10.0f, 0.0f,  28.5f, 8.0f,  1.5f, 2.5f, SHELF },  
        {  74.0f, 0.0f, -20.0f, 4.0f,  6.0f, 2.0f, BOX },    
        {  74.0f, 0.0f,  20.0f, 4.0f,  6.0f, 2.0f, BOX },
    }, // level 5 - plant inspection, 5 points per machine
};

const SpawnDef START_SPAWN = { { -67.0f, 0.5f, -20.0f }, PI / 2.0f, 3.0f };


const std::vector<MachineDef> MACHINES[Machinery::SCENARIO_COUNT] = {
    {}, // level 0
    {}, // level 1
    {}, // level 2
    {}, // level 3
    {
        { "M1", MachineType::Motor,       { -52.0f, 0.0f, -12.0f },  0.0f, 83.0f, MachineState::BearingDefect, Severity::Medium },
        { "M2", MachineType::Pump,        { -36.0f, 0.0f,   9.0f }, 90.0f, 86.0f, MachineState::Cavitation,    Severity::Strong },
        { "M3", MachineType::Fan,         { -20.0f, 0.0f,  -8.0f },  0.0f, 88.0f, MachineState::BladeDamage,   Severity::Strong },
        { "M4", MachineType::Compressor,  {  16.0f, 0.0f, -11.0f },  0.0f, 92.0f, MachineState::Normal,        Severity::Medium },
        { "M5", MachineType::Conveyor,    {  40.0f, 0.0f,   7.0f },  0.0f, 78.0f, MachineState::Normal,        Severity::Medium },
        { "M6", MachineType::AirReceiver, {  60.0f, 0.0f, -10.0f },  0.0f, 74.0f, MachineState::AirLeak,       Severity::Medium },
    }, // level 4
    {
        { "P1", MachineType::Pump,        { -45.0f, 0.0f, -16.0f },   0.0f, 86.0f, MachineState::Normal,        Severity::Medium },
        { "P2", MachineType::Pump,        { -45.0f, 0.0f,   0.0f },   0.0f, 86.0f, MachineState::Cavitation,    Severity::Medium },
        { "P3", MachineType::Pump,        { -45.0f, 0.0f,  16.0f },   0.0f, 86.0f, MachineState::Normal,        Severity::Medium },
        { "K1", MachineType::Compressor,  { -16.0f, 0.0f, -14.0f },   0.0f, 92.0f, MachineState::Normal,        Severity::Medium },
        { "R1", MachineType::AirReceiver, {  -4.0f, 0.0f, -14.0f }, 180.0f, 74.0f, MachineState::AirLeak,       Severity::Weak },
        { "K2", MachineType::Compressor,  { -16.0f, 0.0f,  14.0f },   0.0f, 92.0f, MachineState::BearingDefect, Severity::Medium },
        { "R2", MachineType::AirReceiver, {  -4.0f, 0.0f,  14.0f }, 180.0f, 74.0f, MachineState::Normal,        Severity::Medium },
        { "F1", MachineType::Fan,         {  14.0f, 0.0f, -18.0f },   0.0f, 88.0f, MachineState::BladeDamage,   Severity::Medium },
        { "F2", MachineType::Fan,         {  14.0f, 0.0f,  18.0f },   0.0f, 88.0f, MachineState::Normal,        Severity::Medium },
        { "C1", MachineType::Conveyor,    {  52.0f, 0.0f, -10.0f },   0.0f, 78.0f, MachineState::Normal,        Severity::Medium },
        { "C2", MachineType::Conveyor,    {  52.0f, 0.0f,  10.0f },   0.0f, 78.0f, MachineState::BearingDefect, Severity::Strong },
    }, // level 5
};

const std::vector<GateDef> ROUTES[Machinery::SCENARIO_COUNT] = {
    {
        { { -45.0f, 3.0f, -26.0f }, 3.5f },
        { { -25.0f, 3.0f, -14.0f }, 3.5f },
        { {  -5.0f, 3.0f, -26.0f }, 3.5f },
        { {  15.0f, 3.0f, -14.0f }, 3.5f },
        { {  35.0f, 3.0f, -26.0f }, 3.5f },
        { {  55.0f, 3.0f, -14.0f }, 3.5f },
        { {  74.0f, 3.0f,   0.0f }, 3.5f },
        { {  55.0f, 3.0f,  14.0f }, 3.5f },
        { {  35.0f, 3.0f,  26.0f }, 3.5f },
        { {  15.0f, 3.0f,  14.0f }, 3.5f },
        { {  -5.0f, 3.0f,  26.0f }, 3.5f },
        { { -25.0f, 3.0f,  14.0f }, 3.5f },
        { { -45.0f, 3.0f,  26.0f }, 3.5f },
        { { -55.0f, 3.0f,  21.0f }, 3.5f },
    },
    {
        { { -50.0f, 3.0f, -24.0f }, 3.0f },
        { { -40.0f, 3.0f, -16.0f }, 3.0f },
        { { -30.0f, 3.0f, -24.0f }, 3.0f },
        { { -20.0f, 3.0f, -16.0f }, 3.0f },
        { { -10.0f, 3.0f, -24.0f }, 3.0f },
        { {   0.0f, 3.0f, -16.0f }, 3.0f },
        { {  10.0f, 3.0f, -24.0f }, 3.0f },
        { {  20.0f, 3.0f, -16.0f }, 3.0f },
        { {  30.0f, 3.0f, -24.0f }, 3.0f },
        { {  40.0f, 3.0f, -16.0f }, 3.0f },
        { {  50.0f, 3.0f, -24.0f }, 3.0f },
        { {  60.0f, 3.0f, -16.0f }, 3.0f },
        { {  74.0f, 3.0f,   0.0f }, 3.0f },
        { {  60.0f, 3.0f,  16.0f }, 3.0f },
        { {  50.0f, 3.0f,  24.0f }, 3.0f },
        { {  40.0f, 3.0f,  16.0f }, 3.0f },
        { {  30.0f, 3.0f,  24.0f }, 3.0f },
        { {  20.0f, 3.0f,  16.0f }, 3.0f },
        { {  10.0f, 3.0f,  24.0f }, 3.0f },
        { {   0.0f, 3.0f,  16.0f }, 3.0f },
        { { -10.0f, 3.0f,  24.0f }, 3.0f },
        { { -20.0f, 3.0f,  16.0f }, 3.0f },
        { { -30.0f, 3.0f,  24.0f }, 3.0f },
        { { -40.0f, 3.0f,  16.0f }, 3.0f },
        { { -50.0f, 3.0f,  24.0f }, 3.0f },
        { { -60.0f, 3.0f,  16.0f }, 3.0f },
    },
    {
        { { -50.0f, 2.5f, -24.0f }, 3.0f },
        { { -40.0f, 4.5f, -16.0f }, 3.0f },
        { { -30.0f, 2.5f, -20.0f }, 3.0f }, 
        { { -20.0f, 4.0f, -14.0f }, 3.0f },
        { { -10.0f, 4.0f,  -6.0f }, 3.0f },
        { {   0.0f, 4.0f,   0.0f }, 3.0f }, 
        { {  10.0f, 4.0f,  -8.0f }, 3.0f },
        { {  20.0f, 5.0f, -15.0f }, 3.0f },
        { {  30.0f, 2.5f, -24.0f }, 3.0f },
        { {  40.0f, 6.5f, -20.0f }, 3.0f }, 
        { {  50.0f, 4.0f, -24.0f }, 3.0f },
        { {  60.0f, 3.0f, -16.0f }, 3.0f },
        { {  74.0f, 3.0f,   0.0f }, 3.0f },
        { {  60.0f, 3.0f,  16.0f }, 3.0f },
        { {  50.0f, 4.0f,  24.0f }, 3.0f },
        { {  40.0f, 2.5f,  20.0f }, 3.0f }, 
        { {  30.0f, 4.0f,  24.0f }, 3.0f },
        { {  20.0f, 4.0f,  15.0f }, 3.0f },
        { {  10.0f, 4.0f,   8.0f }, 3.0f },
        { {   0.0f, 4.0f,   0.0f }, 3.0f }, 
        { { -10.0f, 4.0f,   6.0f }, 3.0f },
        { { -20.0f, 5.0f,  15.0f }, 3.0f },
        { { -30.0f, 6.5f,  20.0f }, 3.0f }, 
        { { -40.0f, 4.0f,  24.0f }, 3.0f },
        { { -50.0f, 3.0f,  16.0f }, 3.0f },
        { { -60.0f, 3.0f,   8.0f }, 3.0f },
    },
    {}, // level 3
    {}, // level 4
    {}, // level 5
};

BoundingBox to_box(const MachineryDef &d) {
    return {
        { d.x - d.w / 2.0f, d.y, d.z - d.l / 2.0f },
        { d.x + d.w / 2.0f, d.y + d.h, d.z + d.l / 2.0f },
    };
}

void Machinery::load(Hall &hall, int index) {
    if (index < 0 || index >= SCENARIO_COUNT) {
        return;
    }

    for (const MachineryDef &d : SCENARIOS[index]) {
        hall.add_obstacle(to_box(d), d.color);
    }

    for (const Machine &m : machines(index)) {
        BoundingBox all = { { 1e9f, 1e9f, 1e9f }, { -1e9f, -1e9f, -1e9f } };
        for (const BoundingBox &b : m.colliders()) {
            hall.add_collider(b);
            all.min = Vector3Min(all.min, b.min);
            all.max = Vector3Max(all.max, b.max);
        }
        if (multipoint(index)) {
            const Vector3 c = { (all.min.x + all.max.x) / 2.0f, 0.0f, (all.min.z + all.max.z) / 2.0f };
            hall.add_pad(c, { all.max.x - all.min.x + 1.2f, all.max.z - all.min.z + 1.2f }, BAY);
        }
    }
}

SpawnDef Machinery::spawn(int /*index*/) {
    return START_SPAWN;
}

std::vector<Machine> Machinery::machines(int index) {
    std::vector<Machine> out;
    if (index < 0 || index >= SCENARIO_COUNT) {
        return out;
    }
    for (const MachineDef &d : MACHINES[index]) {
        out.emplace_back(d);
    }
    return out;
}

bool Machinery::sound_vision(int index) {
    return index >= 3;
}

FinishDef Machinery::finish(int index) {
    const SpawnDef s = spawn(index);
    return { { s.position.x, 0.0f, s.position.z }, s.pad_size, s.position.y };
}

std::vector<GateDef> Machinery::route(int index) {
    if (index < 0 || index >= SCENARIO_COUNT) {
        return {};
    }
    return ROUTES[index];
}

Objective Machinery::objective(int index) {
    switch (index) {
    case 0:
    case 1:
    case 2:
        return Objective::Gates;
    case 3:
        return Objective::Explore;
    case 4:
    case 5:
        return Objective::Inspect;
    default:
        return Objective::None;
    }
}

bool Machinery::multipoint(int index) {
    return index == 5;
}
