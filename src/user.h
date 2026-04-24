#ifndef __USER__
#define __USER__
typedef struct s_user User;
typedef struct s_userbase Userbase;
int fGetNumberOfUsers(Userbase* userbase);
char* fGetUsername(User* user);
#endif
