#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include "../ServerCore/CorePch.h"
#include "madbomb.pb.h"

#include <random>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <atomic>

#define LOG_INFO(msg)  do { cout << "[INFO]  " << msg << "\n"; } while(0)
#define LOG_WARN(msg)  do { cout << "[WARN]  " << msg << "\n"; } while(0)
#define LOG_ERROR(msg) do { cout << "[ERROR] " << msg << "\n"; } while(0)
