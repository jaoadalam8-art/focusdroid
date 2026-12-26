#pragma once
#include <Arduino.h>
#include <time.h>

#define RT_DAYS      7
#define RT_SLOTS     8
#define RT_WEEKS     12
#define RT_ALLOC_N   6
#define RT_RULES_N   5


enum RtSlotKind : uint8_t {
  RTK_CORE    = 0,  
  RTK_TUITION = 1,  
  RTK_BGS     = 2,  
  RTK_LANG    = 3,  
  RTK_REST    = 4,  
  RTK_TEST    = 5   
};

struct RtTimeWindow {
  uint16_t startMin;  
  uint16_t endMin;
  const char* label;
};

struct RtSlot {
  const char* subject;
  const char* detail;
  uint8_t kind;       
};

struct RtWeekPlan {
  const char* weekLabel;
  const char* dates;
  const char* phy;
  const char* chem;
  const char* gmath;
  const char* hmath;
  const char* bio;
};

struct RtAlloc {
  const char* group;
  const char* share;
  const char* focus;
  uint8_t kind;
};



static inline uint8_t rtDayFromWday(int tmWday) {
  return (uint8_t)((tmWday + 1) % 7);
}

static const char* const RT_DAY_SHORT[RT_DAYS] = {
  "SAT", "SUN", "MON", "TUE", "WED", "THU", "FRI"
};

static const char* const RT_DAY_FULL[RT_DAYS] = {
  "SATURDAY", "SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY"
};

static const RtTimeWindow RT_WINDOWS[RT_SLOTS]={{360,480,"06:00-08:00"},{480,600,"08:00-10:00"},{600,720,"10:00-12:00"},{720,840,"12:00-14:00"},{840,960,"14:00-16:00"},{960,1080,"16:00-18:00"},{1080,1200,"18:00-20:00"},{1200,1320,"20:00-22:00"}};
static const RtSlot RT_SCHEDULE[RT_DAYS][RT_SLOTS]={{{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST}},
{{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST}},
{{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST}},
{{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST}},
{{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST}},
{{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST}},
{{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST},{"Open slot","Edit on dashboard",RTK_REST}}};
static const RtWeekPlan RT_WEEKS_DATA[RT_WEEKS]={{"Week 1","Self-paced","Review","Review","Review","Review","Review"},
{"Week 2","Self-paced","Review","Review","Review","Review","Review"},
{"Week 3","Self-paced","Review","Review","Review","Review","Review"},
{"Week 4","Self-paced","Review","Review","Review","Review","Review"},
{"Week 5","Self-paced","Review","Review","Review","Review","Review"},
{"Week 6","Self-paced","Review","Review","Review","Review","Review"},
{"Week 7","Self-paced","Review","Review","Review","Review","Review"},
{"Week 8","Self-paced","Review","Review","Review","Review","Review"},
{"Week 9","Self-paced","Review","Review","Review","Review","Review"},
{"Week 10","Self-paced","Review","Review","Review","Review","Review"},
{"Week 11","Self-paced","Review","Review","Review","Review","Review"},
{"Week 12","Self-paced","Review","Review","Review","Review","Review"}};
static const RtAlloc RT_ALLOC_DATA[RT_ALLOC_N]={
{"Core","40%","Study",0},{"Review","20%","Recall",1},{"Social","10%","Notes",2},{"Language","10%","Read",3},{"Rest","10%","Break",4},{"Test","10%","Practice",5}};
static const char* const RT_RULES_DATA[RT_RULES_N]={"Choose a goal","Take breaks","Review mistakes","Try recall","Track progress"};
static const char* const RT_BGS_TIPS="Review one topic at a time.";
static inline int rtDaysUntilExam(const struct tm&){return -1;}
static inline int rtCurrentWeekIndex(const struct tm& now){return (now.tm_yday/7)%RT_WEEKS;}
static inline uint8_t rtActiveSlot(const struct tm& now, bool* isActive) {
  uint16_t mins = (uint16_t)(now.tm_hour * 60 + now.tm_min);
  for (uint8_t i = 0; i < RT_SLOTS; i++) {
    if (mins >= RT_WINDOWS[i].startMin && mins < RT_WINDOWS[i].endMin) {
      if (isActive) *isActive = true;
      return i;
    }
    if (mins < RT_WINDOWS[i].startMin) {
      if (isActive) *isActive = false;
      return i;
    }
  }
  if (isActive) *isActive = false;
  return 0;
}
