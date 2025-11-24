#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <curl/curl.h>

struct memory {
  char *response;
  size_t size;
};

typedef struct {
  char api_url[256];
  char *api_base;
  char *api_getupdate;
  char *api_offset;
  char *api_send;
  char *api_text; 
} url;

typedef struct {
  char *chat_id;
  char *text;
  char *message;
  char *date_str; 
  time_t date_unix;
  struct tm *date;
  char time[20];
  char *name; 
  char *last_name; 
  char *update_id_str;
  int update_id;
} data;

static size_t cb(char *data, size_t size, size_t nmemb, void *clientp)
{
  size_t realsize = nmemb;
  struct memory *mem = clientp;

  char *ptr = realloc(mem->response, mem->size + realsize + 1);
  if(!ptr)
    return 0;  /* out of memory */

  mem->response = ptr;
  memcpy(&(mem->response[mem->size]), data, realsize);
  mem->size += realsize;
  mem->response[mem->size] = 0;

  return realsize;
}

char* get_data (char *key, char *chunk, char type) {
  char *cut = strstr(chunk, key);
  if (cut == NULL) {
    return (cut);
  }
  if (type == 44)
    cut += (strlen(key) + 2);
  else {
      cut += (strlen(key) +3);  
    } 
  char *end = strchr(cut, type);
  int size = end - cut;
  char *dev= calloc(size, sizeof(char));
  strncpy(dev, cut, size);
  dev[size] = '\0';
  return(dev);
}

char* get_access (char *key, char *chunk) {
  char *cut = strstr(chunk, key);
  if (cut == NULL) {
    return (cut);
  }
  cut += (strlen(key) +2);
  return(cut);
}

void read_message (struct memory chunk, data *chat_info, FILE *chat) {
  
  chat_info->update_id_str = get_data("update_id", chunk.response, ',');
      
      if (chat_info->update_id_str != NULL) {
        chat_info->message = get_access("message", chunk.response);
        chat_info->chat_id = get_data("\"id", chat_info->message,',');
        chat_info->update_id = atoi(chat_info->update_id_str);

        chat_info->date_str = get_data("\"date", chunk.response, ',');
        chat_info->date_unix = (time_t)atoll(chat_info->date_str);
        chat_info->date = localtime(&(chat_info->date_unix));
        strftime(chat_info->time, sizeof(chat_info->time), "(%d/%m/%y) %H:%M:%S", chat_info->date);
        chat_info->name = get_data("first_name", chat_info->message, '"');
        chat_info->last_name = get_data("last_name", chat_info->message, '"');
        chat_info->text = get_data("text", chunk.response, '"');

        printf("%s %s %s: %s \n", chat_info->time, chat_info->name, chat_info->last_name, chat_info->text);
        fprintf(chat, "%s %s %s: %s \n", chat_info->time, chat_info->name, chat_info->last_name, chat_info->text);
      }
}

void send_message (CURL *curl, CURLcode res, struct memory chunk, char *token, url api_url, data *chat_info, char *search, FILE *chat) {
  if (chat_info->text == NULL);
  else {
    if (stricmp(chat_info->text, search) == 0) {
          
          free(chunk.response);
          chunk.response = malloc(1);
          chunk.size = 0;
        
          snprintf(api_url.api_url, 256, "%s%s%s%s%s%s%s%s", api_url.api_base, token, api_url.api_send, chat_info->chat_id, api_url.api_text, search, "%20", chat_info->name);
          
          curl_easy_setopt(curl, CURLOPT_URL, api_url.api_url);
          curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
          curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
          curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, cb);
          curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);

          res = curl_easy_perform(curl);
    
        if (res != 0) 
            printf("Error Código: %d\n", res);

        int temp = chat_info->update_id;
        *chat_info = (data){0};
        chat_info->update_id = temp;
        
        chat_info->message = get_access("message", chunk.response);

        chat_info->date_str = get_data("\"date", chunk.response, ',');
        chat_info->date_unix = (time_t)atoll(chat_info->date_str);
        chat_info->date = localtime(&(chat_info->date_unix));
        strftime(chat_info->time, sizeof(chat_info->time), "(%d/%m/%y) %H:%M:%S", chat_info->date);
        chat_info->name = get_data("first_name", chat_info->message, '"');
        chat_info->last_name = get_data("last_name", chat_info->message, '"');
        chat_info->text = get_data("text", chunk.response, '"');
        
        printf("%s %s: %s \n", chat_info->time, chat_info->name, chat_info->text);
        fprintf(chat, "%s %s: %s \n", chat_info->time, chat_info->name, chat_info->text);
      }
    }
  }

int main(void)
{  
  url api_url;
  api_url.api_base = "https://api.telegram.org/bot";
  api_url.api_getupdate = "/getUpdates";
  api_url.api_offset = "?offset=";
  api_url.api_send = "/sendMessage?chat_id=";
  api_url.api_text = "&text=";

  char token[50]= {0};
  
  FILE *p = fopen ("C:\\tpi\\token.txt", "r");
if (p==NULL) {
  printf("No se pudo abrir el archivo del token");
  exit(1);
}
  FILE *chat = fopen("C:\\tpi\\chat_bot.txt", "a+");
if (chat==NULL) {
  printf("No se pudo abrir el archivo del chat");
  exit(1);
}
    fscanf(p, "%49s", token);
    fclose (p);
    snprintf(api_url.api_url, 256, "%s%s%s", api_url.api_base, token, api_url.api_getupdate);
  
  while (1) {
  CURLcode res;
  CURL *curl = curl_easy_init();
  struct memory chunk = {0};
  data chat_info = {0};

  if(curl) {
    curl_easy_setopt(curl, CURLOPT_URL, api_url.api_url);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);

    res = curl_easy_perform(curl);
    if (res != 0) 
      printf("Error Código: %d\n", res);

        read_message(chunk, &chat_info, chat);
        send_message (curl, res, chunk, token, api_url, &chat_info, "Hola", chat);
        send_message (curl, res, chunk, token, api_url, &chat_info, "Adios", chat);
        send_message (curl, res, chunk, token, api_url, &chat_info, "Chau", chat);
        send_message (curl, res, chunk, token, api_url, &chat_info, "Hello", chat);
        send_message (curl, res, chunk, token, api_url, &chat_info, "Hi", chat);
        send_message (curl, res, chunk, token, api_url, &chat_info, "Hey", chat);
        send_message (curl, res, chunk, token, api_url, &chat_info, "Bye", chat);
        send_message (curl, res, chunk, token, api_url, &chat_info, "Goodbye", chat);
        
        snprintf(api_url.api_url, 256, "%s%s%s%s%d", api_url.api_base, token, api_url.api_getupdate, api_url.api_offset, ++(chat_info.update_id));
      }
      curl_easy_cleanup(curl);
      free(chunk.response);
      free(chat_info.update_id_str);
      free(chat_info.date_str);
      free(chat_info.chat_id);
      free(chat_info.name);
      free(chat_info.last_name);
      free(chat_info.text);
      sleep(1);
    }
  fclose(chat);
}
