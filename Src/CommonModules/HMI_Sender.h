#pragma once
#include <stdint.h>
#include "Handler.h"

void HMI_send(const char *format, ...);
void HMI_send_filter_type(FilterType type);
void HMI_send_study_finish();

