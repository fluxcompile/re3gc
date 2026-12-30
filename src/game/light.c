#include "types.h"
#include "game_work.h"
#include "be_flg.h"
#include "room.h"
#include "sub.h"

/* Light zones: a room can split each cut into zones (rectangles or other areas), each with its own
   light set. Every model picks the light set of the zone it stands in once a frame. */

/* One zone, 0xC bytes for Type 0 (a rectangle), 0x14 bytes otherwise. */
typedef struct LIGHT_ZONE {
  uchar Flg;     /* 0x0, 2: off */
  uchar Type;    /* 0x1 */
  ushort No;     /* 0x2, light set */
  short Area[1]; /* 0x4 */
} LIGHT_ZONE;

void *Light_zone_get(long *pPos);

ulong Light_zone_no;

void Light_zone_set(void) {
  GAME_WORK *pG;
  OM_WORK *pOm;
  OM_WORK *p;
  OM_WORK **pp;
  OM_WORK **pEnd;

  pG = &G;
  pEnd = (OM_WORK **)pG->pEnemy_end;
  for (pp = (OM_WORK **)pG->pEnemy; pp != pEnd; pp++) {
    p = *pp;
    if (p->Be_flg & BE_ACTIVE) {
      if (p->Be_flg & BE_LIGHT_NO) {
        p->pLight = pG->pLight[pG->Cbuf_id][p->Light_no];
      } else {
        p->pLight = Light_zone_get(&p->Pos_x);
      }
    }
  }
  for (pOm = pG->Ob_model; pOm != pG->pObj_work_end; pOm++) {
    if (pOm->Be_flg & BE_ACTIVE) {
      if (pOm->Be_flg & BE_LIGHT_NO) {
        pOm->pLight = pG->pLight[pG->Cbuf_id][pOm->Light_no];
      } else {
        pOm->pLight = Light_zone_get(&pOm->Pos_x);
      }
    }
  }
}

void *Light_zone_get(long *pPos) {
  GAME_WORK *pG;
  LIGHT_ZONE *pZ;
  LIGHT_ZONE_DATA *pD;
  ulong n;
  uchar *p;
  short *pArea;

  pG = &G;
  Light_zone_no = 0;
  if (pG->Zone_num) {
    pD = pG->pRoom->pZone;
    if (pD->Cut <= pG->Cut_no) {
      return pG->pLight_def;
    }
    p = (uchar *)pD + pD->Ofs[pG->Cut_no];
    n = *(ushort *)p;
    pZ = (LIGHT_ZONE *)(p + 4);
    for (; n != 0; n--) {
      if (pZ->Type == 0) {
        if ((pZ->Flg & 2) == 0 && Hit_ck_box(pPos, (HIT_BOX *)pZ->Area)) {
          Light_zone_no = pZ->No;
          return pG->pLight[pG->Cbuf_id][pZ->No];
        }
        pZ = (LIGHT_ZONE *)((uchar *)pZ + 0xC);
      } else {
        if ((pZ->Flg & 2) == 0) {
          pArea = pZ->Area;
          if (Hit_ck_point4((VECTOR *)pPos, (struct ROOM_CCUT *)((LIGHT_ZONE *)((uchar *)pArea - 4)))) {
            Light_zone_no = pZ->No;
            return pG->pLight[pG->Cbuf_id][pZ->No];
          }
        }
        pZ = (LIGHT_ZONE *)((uchar *)pZ + 0x14);
      }
    }
  }
  return pG->pLight_def;
}

void Light_zone_init(void) {
  GAME_WORK *pG;
  ulong i;
  ulong j;
  ROOM *pRoom;
  ulong n;

  pG = &G;
  pG->Zone_num = 0;
  pRoom = pG->pRoom;
  if (pRoom->pZone) {
    n = pRoom->pZone->Num;
    if (n == 0) {
      pRoom->pZone = 0;
    } else {
      i = 0;
      do {
        pG->pLight[i][0] = pG->Light_buf[i];
        j = 1;
        do {
          pG->pLight[i][j] = pG->pFree_work;
          pG->pFree_work += 0x1000;
          j++;
        } while (j < n + 1);
        i++;
      } while (i < 2);
      pG->Zone_num = n;
      j = 0;
      do {
        i = 0;
        do {
          i++;
        } while (i < n);
        j++;
      } while (j < 2);
    }
  }
}
