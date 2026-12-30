#ifndef SCREENS_H
#define SCREENS_H

#include "types.h"

struct ENEMY_WORK;

/* Entry points of the screens and modes that monitor.c starts. */

void Config_main(void);
void Ending(void);
void Epilog(void);
void Game_loop(void);
void Jill_sel(void);
void Musicbox(void);
void Opening_main(void);
void Computer_main(void);
void R214_ol_main(void);
void Result_main(void);
void Staff_roll(void);
void Title_work_clr(void);
void Title(void);
void Warning(void);
void Parts_sa_set(struct ENEMY_WORK *pEm, uchar *pDat);

#endif
