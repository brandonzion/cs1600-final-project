#pragma once
// just record the requested timeout and number of refreshes
struct FakeWDT {
    unsigned long requested=0;
    unsigned feeds=0;
    bool begin(unsigned long timeout) { requested=timeout; return true; }
    void refresh() { ++feeds; }
};
inline FakeWDT WDT;
