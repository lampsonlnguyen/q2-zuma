#ifndef ZUMA_RESUME_H
#define ZUMA_RESUME_H
/* Versioned, checksummed native save data. Caller validates game semantics. */
int resume_read(const char *path,void *data,unsigned size);
int resume_write(const char *path,const char *temporary,const void *data,unsigned size);
#endif
