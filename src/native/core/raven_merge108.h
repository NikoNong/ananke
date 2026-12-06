#ifndef CROWNLESS_RAVEN_MERGE108_H
#define CROWNLESS_RAVEN_MERGE108_H
#include <stddef.h>
/* 1 supplies a new, NUL-terminated game document; 0 leaves it untouched;
 * -1 rejects a collision, malformed input or allocation failure. */
typedef struct {
    void *(*allocate)(size_t);
    void (*release)(void *);
} RavenMemory108;
int raven_rows108(const char *stock, size_t size, const char *plan, size_t bytes,
                  int chapter_presentation, const RavenMemory108 *memory, char **out, size_t *length);
int raven_xml108(const char *stock, size_t size, const char *plan, size_t bytes,
                 int dialogues, const RavenMemory108 *memory, char **out, size_t *length);
int raven_fields114(const char *stock,size_t size,const char *plan,size_t bytes,
                    const RavenMemory108 *memory,char **out,size_t *length);
int raven_roster_layer117(const char *stock,size_t size,const char *markers,size_t bytes);
int raven_people117(const char *stock,size_t size,const char *plan,size_t bytes,
                    const RavenMemory108 *memory,char **out,size_t *length);
#endif
