#ifndef MONITOR_H
#define MONITOR_H

class Monitor {
public:
  static void printStats();

  static void printEvery(unsigned long intervalMs);

private:
  static unsigned long _lastPrintTime;
};

#endif // MONITOR_H
