#pragma once
bool webHistorySettings(cJSON* settings) {
  return settings &&
    cJSON_AddNumberToObject(settings, "hours", historySettings.hours) &&
    cJSON_AddNumberToObject(settings, "raw", historySettings.rawDays) &&
    cJSON_AddNumberToObject(settings, "summary", historySettings.summaryDays) &&
    cJSON_AddNumberToObject(settings, "events", historySettings.eventDays) &&
    cJSON_AddNumberToObject(settings, "pumps", historySettings.pumpDays) &&
    cJSON_AddNumberToObject(settings, "errors", historySettings.errorDays);
}

void webHistoryStatus(cJSON* result) {
  cJSON_AddBoolToObject(result,"maintenance_error",historyMaintenanceError);
  cJSON_AddBoolToObject(result,"maintenance_pending",historyClear || historyFormat);
  cJSON_AddBoolToObject(result,"mounted",historyMounted);cJSON_AddBoolToObject(result,"error",historyError || historyMaintenanceError);
  cJSON_AddNumberToObject(result,"capacity",historyCapacity);cJSON_AddNumberToObject(result,"pending",historyNext-historySaved-1);
  cJSON_AddNumberToObject(result,"drops",historyDrops);cJSON_AddNumberToObject(result,"last_save_age_s",historyNow()-historyLastSave);
  cJSON_AddNumberToObject(result,"next_save_s",std::max((int64_t)0,(int64_t)historySettings.hours*3600-(int64_t)(historyNow()-historyLastSave)));
  webHistorySettings(cJSON_AddObjectToObject(result, "settings"));
}
void webHistoryQuery(cJSON* input,cJSON* result) {
  long after=0;if(!webInteger(input,"after",0,INT32_MAX,after)||cJSON_GetArraySize(input)!=1){webError(result,400,"invalid_history_cursor");return;}
  uint32_t end=historyNext;uint32_t first=std::max((uint32_t)after+1,end>historyCapacity?end-historyCapacity:1U);
  cJSON* rows=cJSON_AddArrayToObject(result,"rows");int count=0;uint32_t cursor=first-1;
  for(uint32_t seq=first;seq<end&&count<20;seq++) {
    cursor=seq;HistoryRecord r;if(!historyGet(seq,r)||!historyRetained(r))continue;
    cJSON* row=cJSON_CreateArray();cJSON_AddItemToArray(rows,row);
    // Positional compact schema: sequence,boot,uptime,utc,type,pumps,state,reason,valid,14 values.
    uint64_t stamp=r.utc;uint64_t utc=historyUtc();if(!stamp&&utc&&r.boot==historyBoot)stamp=utc-historyNow()+r.uptime;
    double head[]={double(r.sequence),double(r.boot),double(r.uptime),double(stamp),double(r.type),double(r.pumps),double(r.state),double(r.reason),double(r.valid)};
    for(double n:head)cJSON_AddItemToArray(row,cJSON_CreateNumber(n));
    for(int i=0;i<14;i++)cJSON_AddItemToArray(row,cJSON_CreateNumber(r.value[i]));
    count++;
  }
  cJSON_AddNumberToObject(result,"cursor",cursor);cJSON_AddBoolToObject(result,"more",cursor+1<end);
  cJSON_AddNumberToObject(result,"boot",historyBoot);cJSON_AddNumberToObject(result,"uptime",historyNow());cJSON_AddNumberToObject(result,"utc",historyUtc());
}
