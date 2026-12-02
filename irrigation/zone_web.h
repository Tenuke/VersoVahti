#pragma once
// Called only from the existing authenticated, origin/CSRF-checked loop job.
struct WebZoneTicket { char token[33];uint32_t issued;int id;bool running,used; };
WebZoneTicket webZoneTickets[4]={};
void invalidateZoneTickets(){memset(webZoneTickets,0,sizeof(webZoneTickets));}
void webZoneState(cJSON* result) {
  if(!zoneSettingsReady){webError(result,503,"zone_settings_locked");return;}
  if(!writeZoneJson(cJSON_AddObjectToObject(result,"zone_control"),zoneSettings)) {webError(result,503,"out_of_memory");return;}
  cJSON_AddBoolToObject(result,"available",ZONE_CONTROL_IMPLEMENTED);
  cJSON_AddNumberToObject(result,"confirmation_ms",ZoneChangeCoordinator::LifetimeMs);
}
bool webZonePost(const char* path,cJSON* input,cJSON* result) {
  bool prepare=!strcmp(path,"/api/zones/prepare"),commit=!strcmp(path,"/api/zones/commit"),cancel=!strcmp(path,"/api/zones/cancel");
  bool ticket=!strcmp(path,"/api/zones/ticket"),manual=!strcmp(path,"/api/zones/manual");
  if(!prepare && !commit && !cancel && !ticket && !manual)return false;
  factoryResetPending=wifiClearPending=false;
  if(prepare) {
    cancelWebConfirmation();ZoneSettings target;
    if(!readZoneJson(input,target)){webError(result,400,"invalid_zone_settings");return true;}
    ZoneChangeResult r=prepareZoneChange(target,ZoneCommandChannel::Web);
    if(r!=ZoneChangeResult::Ready){webError(result,409,zoneChangeName(r));return true;}
    webRandomToken(zoneWebChangeToken);zoneWebChangeRequest=zoneChanges.id();
    cJSON_AddStringToObject(result,"confirmation",zoneWebChangeToken);
    ZoneCommandIO io;
    cJSON_AddBoolToObject(result,"requires_stop",(zoneChanges.affected(zoneSettings)&io.snapshot().running)!=0);
    cJSON_AddNumberToObject(result,"valid_for_ms",ZoneChangeCoordinator::LifetimeMs);
    return true;
  }
  if(commit || cancel) {
    const char* token=webText(input,"confirmation");
    if(!token || cJSON_GetArraySize(input)!=(commit?2:1) || !webTokenMatches(zoneWebChangeToken,token)) {
      webError(result,409,"zone_confirmation_mismatch");return true;
    }
    if(cancel){cancelWebConfirmation();return true;}
    cJSON* stop=cJSON_GetObjectItemCaseSensitive(input,"stop");
    if(!cJSON_IsBool(stop)){webError(result,400,"invalid_zone_commit");return true;}
    ZoneChangeResult r=commitZoneChange(zoneWebChangeRequest,cJSON_IsTrue(stop),ZoneCommandChannel::Web);
    if(r!=ZoneChangeResult::NeedsStop)zoneWebChangeToken[0]='\0';
    if(r!=ZoneChangeResult::Applied)webError(result,r==ZoneChangeResult::StorageError || r==ZoneChangeResult::StopFailed ? 503:409,zoneChangeName(r));
    return true;
  }
  cancelWebConfirmation();
  if(ticket) {
    long id;const char* action=webText(input,"action");
    if(cJSON_GetArraySize(input)!=2 || !webInteger(input,"id",0,3,id) || !action || (strcmp(action,"on") && strcmp(action,"off"))) {
      webError(result,400,"invalid_zone_request");return true;
    }
    for(auto& t:webZoneTickets) {
      if(t.token[0] && !t.used && webTicketFresh(millis(),t.issued))continue;
      webRandomToken(t.token);t.issued=uint32_t(millis());t.id=int(id);t.running=!strcmp(action,"on");t.used=false;
      cJSON_AddStringToObject(result,"ticket",t.token);cJSON_AddNumberToObject(result,"valid_for_ms",WEB_TICKET_MS);return true;
    }
    webError(result,429,"too_many_pending_zone_commands");return true;
  }
  const char* token=webText(input,"ticket");
  if(!token || cJSON_GetArraySize(input)!=1){webError(result,400,"invalid_zone_ticket");return true;}
  for(auto& t:webZoneTickets)if(webTokenMatches(t.token,token)) {
    if(t.used || !webTicketFresh(millis(),t.issued)){webError(result,409,"expired_or_used_ticket");return true;}
    t.used=true;ZonePumpResult r=controlZoneManual(t.id,t.running);
    if(r!=ZonePumpResult::Applied)webError(result,409,zonePumpName(r));return true;
  }
  webError(result,409,"unknown_zone_ticket");return true;
}
