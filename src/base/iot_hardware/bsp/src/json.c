#include "json.h"


//解析json数据包
int parse_json_data(uint8_t *pstr)
{
   int distance;
  if (pstr == NULL || (strlen((char *)pstr) <= 3))
    return ;
   //cJSON_Parse函数的作用是将输入的JSON字符串解析为一个cJSON对象 json_root
  cJSON *json_root = cJSON_Parse((const char *)pstr);
  if(json_root){
  
   //从 对象 中 获取 项目 "string"
    cJSON *json_status = cJSON_GetObjectItem(json_root, "status");
    if(json_status)
    {
      //从 对象 中 获取 项目 "distance"
      cJSON *json_distance = cJSON_GetObjectItem(json_status, "distance");
      if(json_distance)
      {
        //将解析到的数据, 赋值给 distance
        distance = json_distance->valueint;
      } 
      json_distance = NULL;
    json_status = NULL;
  }
  //释放 json_root 对象
  cJSON_Delete(json_root);
  json_root = NULL;//置位NULL
}
  return distance;
}