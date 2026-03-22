// LUTs.h
#pragma once
#include "App.h"

extern BYTE* g_lutGamma16;
extern BYTE* g_lutLog16;   // currently Cineon — swap for other logs here

void BuildLUTs();
// To add LogC3: add g_lutLogC3_16, build it in BuildLUTs()