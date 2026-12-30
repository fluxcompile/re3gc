/* Step counter of the weapon part's animation. */

/* Rumble values by weapon (from weapon 2), six bytes each. */
#define PL_RUMBLE(W) (((uchar (*)[6])Pl_weapon_rumble_tbl)[W])

typedef void (*PL_WEP_FUNC)(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);

void *pl_mv05_t2_spr[20] = {pl_w01_t2_move, pl_w02_t2_move, pl_w02_t2_move, pl_w04_t2_move, pl_w05_t2_move, pl_w06_t2_move, pl_w07_t2_move, pl_w08_t2_move, pl_w09_t2_move, pl_w0a_t2_move, pl_w0b_t2_move, pl_w0c_t2_move, pl_w0d_t2_move, pl_w0e_t2_move, pl_w0f_t2_move, pl_w10_t2_move, pl_w11_t2_move, pl_w11_t2_move, pl_w13_t2_move, pl_w14_t2_move};
uchar Pl_weapon_kyan[0x3C] = {0x85, 0x05, 0x32, 0x86, 0x08, 0x0C, 0x86, 0x08, 0x0C, 0x89, 0x0A, 0x1B, 0x87, 0x0A, 0x17, 0x8A, 0x0C, 0x1E, 0x8A, 0x0C, 0x1E, 0x8A, 0x0C, 0x1E, 0x8A, 0x0C, 0x1E, 0xB2, 0x32, 0x32, 0x32, 0x32, 0x32, 0x85, 0x07, 0x08, 0x86, 0x07, 0x0C, 0x8A, 0x0C, 0x08, 0x8A, 0x0C, 0x08, 0x86, 0x07, 0x0B, 0x86, 0x08, 0x0E, 0x86, 0x08, 0x0E, 0x89, 0x0A, 0x1B, 0x85, 0x07, 0x1E};
/* Turn speed while aiming. 0x80: no step while firing. */
uchar Pl_weapon_rot[0x14] = {0xB0, 0xA0, 0xA0, 0x98, 0xA0, 0x98, 0x98, 0x98, 0x98, 0x10, 0x98, 0xA0, 0xA0, 0xA0, 0xA0, 0xA0, 0xA0, 0xA0, 0x18, 0xA0};
/* Motion set: 0 one hand, 1 long gun, 2 heavy. 0x80: can fire straight out of a dodge. */
uchar Pl_weapon_mot_type[0x15] = {0x00, 0x00, 0x80, 0x80, 0x01, 0x00, 0x01, 0x01, 0x01, 0x01, 0x02, 0x02, 0x00, 0x80, 0x01, 0x01, 0x00, 0x80, 0x80, 0x01, 0x00};
uchar Pl_weapon_rumble_tbl[0x73] = {0x03, 0x05, 0xFA, 0x00, 0x00, 0x00, 0x03, 0x05, 0xFA, 0x00, 0x00, 0x00, 0x04, 0x09, 0xE6, 0xE6, 0x00, 0x08, 0x05, 0x07, 0xFA, 0xFA, 0x00, 0x0B, 0x05, 0x07, 0xE6, 0xC8, 0x00, 0x07, 0x05, 0x07, 0xE6, 0xC8, 0x00, 0x07, 0x05, 0x07, 0xE6, 0xC8, 0x00, 0x07, 0x05, 0x07, 0xE6, 0xC8, 0x00, 0x07, 0x0F, 0x0F, 0xFA, 0xFA, 0x00, 0x14, 0x02, 0x01, 0xFA, 0xC8, 0x00, 0x28, 0x05, 0x07, 0xE6, 0xC8, 0x00, 0x07, 0x04, 0x05, 0xC8, 0x00, 0x00, 0x00, 0x02, 0x01, 0xC8, 0x96, 0x00, 0x04, 0x02, 0x01, 0xC8, 0x96, 0x00, 0x14, 0x04, 0x09, 0xC8, 0xC8, 0x00, 0x06, 0x04, 0x05, 0xFA, 0xC8, 0x00, 0x03, 0x04, 0x05, 0xFA, 0xC8, 0x00, 0x03, 0x05, 0x0A, 0xFA, 0xFA, 0x00, 0x09, 0x04, 0x07, 0xC8, 0xB4, 0x00, 0x05, 0x00};
void *pl_mv05_w0_tbl[11] = {pl_mv05_w1_t0, pl_mv05_w1_t1, pl_mv05_w0_t2, pl_mv05_w1_t3, pl_mv05_w2_t4, pl_mv05_w1_t5, pl_mv05_w0_t6, pl_mv05_w0_t7, pl_mv05_w0_t8, pl_mv05_w0_t9, pl_mv05_w0_t10};
void *pl_mv05_w1_tbl[11] = {pl_mv05_w1_t0, pl_mv05_w1_t1, pl_mv05_w1_t2, pl_mv05_w1_t3, pl_mv05_w2_t4, pl_mv05_w1_t5, pl_mv05_w0_t6, pl_mv05_w0_t6, pl_mv05_w0_t8, pl_mv05_w0_t9, pl_mv05_w0_t10};

void pl_mv05_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
}

void pl_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Sft;

  Pl_mv05_cnt++;
  if ((G.System_flg & SYS_EASY) && !pEm->Damage_cnt && pEm->Routine_2 <= 5) {
    if ((pEm->Be_flg & BE_DODGE) && Pl_mv05_cnt % 5 == 0) {
      Sft = Rnd() & 3;
      if ((Rnd() >> Sft) & 1) {
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
        Pl_mv[pEm->Routine_1](pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
        return;
      }
    }
    if (Rnd() & 1) {
      pEm->Be_flg |= BE_SHOVE;
    }
  }
  G.Status_flg |= STAT_PL_BUSY;
  G.Status_flg |= STAT_STATUS_LOCK;
  Pl_wep_proc_tbl[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1](pEm, Kan, Seq, G.Key);
  if (!pEm->Spd_x && (pEm->Routine_2 || !pEm->Hokan_flg)) {
    Foot_set_pl(pEm, 0, ((uchar (*)[3])Pl_weapon_kyan)[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][0] >> 7);
  }
}

void pl_mv05_w0(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  ((PL_WEP_FUNC)pl_mv05_w0_tbl[pEm->Routine_2])(pEm, Kan, Seq, Key);
}

void pl_mv05_w0_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  void Limb_seq();
  void RotMatrix();
  MATRIX *CompM(MATRIX *m0, MATRIX *m1, MATRIX *m2);
  MATRIX M;
  MATRIX M2;
  SVECTOR Rot;
  SVECTOR Sv;
  PARTS_W *pP;
  ENEMY_WORK *pAt;
  short Lo;
  short Hi;
  short Gy;

  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, (Aim_dir << 1) + 0x30001);
    *(ulong *)&pEm->Limb_no = Swap32((Aim_dir << 1) + 0x30001);
    pEm->Timer3 = 0;
    pEm->Timer2 = 0;
  }
  if (!(Key & (KEY_AIM | KEY_AIM_OBJ)) &&
      pEm->Move_cnt > (((uchar (*)[3])Pl_weapon_kyan)[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][2] & 0x7F)) {
    SET_ROUTINE_2_3_W(pEm, 1);
    return;
  }
  if (Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x200)) {
    SET_ROUTINE_2_3_W(pEm, 1);
  }
  pEm->Be_flg |= BE_LIMB;
  Limb_seq(PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x200);
  Limb_move((struct LIMB_WORK *)pEm, 0x200);
  if (!(Key & (KEY_AIM | KEY_AIM_OBJ)) && pEm->Move_cnt > 20) {
    SET_ROUTINE_2_3_W(pEm, 1);
    *(ulong *)&pEm->Spd_x = 0;
    pEm->Spd_z = 0;
    return;
  }
  pP = pEm->pSin_parts_ptr;
  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  Sv.vx = 0;
  Sv.vz = 300;
  Sv.vy = 0;
  if (pEm->Id >= 8) {
    Sv.vx = 0;
    Sv.vz = 200;
    Sv.vy = 0;
  }
  ApplyMatrixSV((MATRIX *)pEm->M, &Sv, &Sv);
  CompM((MATRIX *)pEm->M, (MATRIX *)pP->M, &M);
  CompM(&M, (MATRIX *)pP[2].M, &M);
  CompM(&M, (MATRIX *)pP[3].M, &M);
  CompM(&M, (MATRIX *)pP[4].M, &M);
  if (pEm->Water) {
    if (pEm->Water < pEm->Ground - 500 && pEm->Move_cnt < 10 && (pEm->Move_cnt & 1)) {
      Pl_water(pEm);
    }
    if (pEm->Water < M.t[1]) {
      Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0x60C, pEm->Cdir_y), &M, 0, 0);
      if (pEm->Timer2 == 0) {
        pEm->Timer2 = 1;
        Snd_se_stad(0x10109, (struct SND_POS *)pP->Workm.t, 0, 0);
      }
    }
  }
  pAt = 0;
  Lo = 6;
  Hi = 13;
  if (pEm->Id < 8) {
    Lo = 5;
    Hi = 12;
  }
  if (pEm->Move_cnt > Lo && pEm->Move_cnt < Hi) {
    pP = pEm->pSin_parts_ptr + 4;
    Rot.vx = 0;
    Rot.vy = pEm->Cdir_y;
    Rot.vz = -ANG_90;
    RotMatrix(&Rot, &M2);
    M2.t[0] = M.t[0];
    M2.t[1] = M.t[1];
    M2.t[2] = M.t[2];
    pAt = (struct ENEMY_WORK *)Weapon_at_ck(&M2, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    if (Weapon_at_ck_obj(&M2, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK)) {
      Snd_se_stad(0x10108, (struct SND_POS *)pP->Workm.t, 0, 0);
    }
    M.t[0] += Sv.vx;
    M.t[2] += Sv.vz;
    Gy = Sca_get_ground((VECTOR *)M.t, 10, 0x2040, 0x10);
    if (Gy < M.t[1]) {
      SET_ROUTINE_2_3_W(pEm, 7);
      SET_MOTION_W(pEm, 0x30007);
      *(ulong *)&pEm->Limb_no = Swap32(0x30007);
      Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x400);
      pEm->Be_flg |= BE_LIMB;
      Limb_seq(PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x400);
      Limb_move((struct LIMB_WORK *)pEm, 0x400);
      Snd_se_stad(0x10108, (struct SND_POS *)pP->Workm.t, 0, 0);
      Rumble_pulse(6, 0);
      Rumble_set(3, 200, 0);
      return;
    }
  }
  if (pAt) {
    pP = pEm->pSin_parts_ptr + 4;
    Snd_se_stad(0x10106, (struct SND_POS *)pP->Workm.t, 0, 0);
    pEm->Timer3 = 3;
    pEm->Timer1 = (pAt->Be_flg & BE_BLOOD_MASK) >> 22;
    if (pEm->Timer1 == 3) {
      pEm->Timer1 = 7;
    }
    Rumble_set(8, 160, 0);
  }
  if (pEm->Timer3) {
    pP = pEm->pSin_parts_ptr + 4;
    Rot.vx = 200;
    Rot.vy = 200;
    Rot.vz = 0;
    if (pEm->Id < 8) {
      Rot.vx = -200;
    }
    Esp_call(ESP_BIT((uchar)(pEm->Timer1 & 0xF), 0, 0, ESP_BLOOD), ESP_MAG_DIR(0xF38, pEm->Cdir_y), &pP->Workm, &Rot, 0);
    Esp_call(ESP_BIT((uchar)(pEm->Timer1 & 0xF), 0, 0x17, ESP_BLOOD), ESP_MAG_DIR(0xF38, pEm->Cdir_y), &pP->Workm, &Rot, 0);
    pEm->Timer3--;
  }
  ((void (*)(ENEMY_WORK *))pl_mv05_t2_spr[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1])(pEm);
}

void pl_mv05_w0_t7(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR Spd;
  SVECTOR Pos;

  if (pEm->Water && pEm->Water < pEm->Ground - 500 && !(pEm->Move_cnt & 1) && pEm->Move_cnt < 9) {
    pP = pEm->pSin_parts_ptr;
    CompM((MATRIX *)pEm->M, (MATRIX *)pP->M, &pP->Workm);
    Pos.vx = pP->Workm.t[0];
    Pos.vy = pEm->Water;
    Pos.vz = pP->Workm.t[2];
    Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, pEm->Cdir_y - Rnd() * 4), &IDMATRIX, &Spd, 0);
    Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, pEm->Cdir_y + ANG_180 - Rnd() * 4), &IDMATRIX, &Pos, 0);
    Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0x800, Rnd() * 16), &IDMATRIX, &Pos, 0);
    Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, Rnd() * 16), &IDMATRIX, &Pos, 0);
    Spd.vx = ANG_90;
    Spd.vy = 0;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 2, ESP_RIPPLE), ESP_MAG_DIR(0x2000, pEm->Cdir_y), &IDMATRIX, &Pos, &Spd);
  }
  if (Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x400)) {
    SET_ROUTINE_2_3_W(pEm, 1);
  }
  pEm->Be_flg |= BE_LIMB;
  Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x400);
  Limb_move((struct LIMB_WORK *)pEm, 0x400);
}

void pl_mv05_w1(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  ((PL_WEP_FUNC)pl_mv05_w1_tbl[pEm->Routine_2])(pEm, Kan, Seq, Key);
}

void pl_mv05_w1_t0(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  void Goto00();
  PARTS_W *pP;
  long *pNp;
  ENEMY_WORK *pTa;
  long Ok;
  long L;
  short d;
  short r;
  SVECTOR Spd;
  SVECTOR Pos;

  switch (pEm->Routine_3) {
  case 0:
    DPRINTF("---------------------------------------------KAMAE2\n");
    pEm->Routine_3 = 1;
    pEm->Timer0 = 7;
    SET_MOTION(pEm, 0, 0, 7, 0);
    *(ulong *)&pEm->Limb_no = Swap32(0x70000);
    pEm->Neck_flg |= NECK_FORWARD;
    pEm->Timer3 = 0;
    pEm->Timer2 = 0;
    Ok = 0;
    if (Key & KEY_AIM_OBJ) {
      DPRINTF("---------------------------------------------OBJ SEARCH\n");
      pNp = Obj_search(pEm, 0);
      if (pNp) {
        pEm->Neck_point_x = pNp[0];
        pEm->Neck_point_z = pNp[2];
        pEm->Timer3 = 1;
        Ok = 1;
        pEm->Timer2 = 2;
      }
    }
    if (Ok == 0) {
      d = 0;
      if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_KNIFE) {
        d = 3000;
      }
      r = Em_ck(pEm, d);
      if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_KNIFE && r == 0) {
        Em_ck(pEm, 0);
      }
      if (pEm == pEm->pEnemy_ptr) {
        pEm->Timer2 = 1;
      }
    }
    Aim_dir = 0;
    if (pEm->Spd_x > 10) {
    } else {
      pEm->Spd_x < -10;
    }
    pEm->Spd_x = 0;
    pEm->Spd_z = 0;
    if (pEm->Water && pEm->Water < pEm->Ground - 500) {
      pP = pEm->pSin_parts_ptr;
      CompM((MATRIX *)pEm->M, (MATRIX *)pP->M, &pP->Workm);
      Pos.vx = pP->Workm.t[0];
      Pos.vy = pEm->Water;
      Pos.vz = pP->Workm.t[2];
      Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, pEm->Cdir_y - Rnd() * 4), &IDMATRIX, &Spd, 0);
      Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, pEm->Cdir_y + ANG_180 - Rnd() * 4), &IDMATRIX, &Pos, 0);
      Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0x800, Rnd() * 16), &IDMATRIX, &Pos, 0);
      Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, Rnd() * 16), &IDMATRIX, &Pos, 0);
      Spd.vx = ANG_90;
      Spd.vy = 0;
      Spd.vz = 0;
      Esp_call(ESP_BIT(0, 0, 2, ESP_RIPPLE), ESP_MAG_DIR(0x2000, pEm->Cdir_y), &IDMATRIX, &Pos, &Spd);
    }
  case 1:
    pEm->Be_flg |= BE_SHOVE;
    if (pEm->Move_cnt < 5 && (pEm->Type & PL_TYPE_WEAPON_MASK) > ITEM_KNIFE && pEm->Life > 20 &&
        (pEm->Be_flg & BE_DODGE)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
      Pl_mv[pEm->Routine_1](pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
      break;
    }
    if ((Key & KEY_AIM_DOWN) && pEm->Timer3 == 0) {
      Em_ck(pEm, 3000);
      pEm->Timer3 = 1;
      if (pEm == pEm->pEnemy_ptr) {
        pEm->Timer2 = 1;
      }
    }
    if (!(Main.Ctrl_flg & CTRL_AIM_MANUAL)) {
      if (pEm->Timer2 == 0) {
        pTa = pEm->pEnemy_ptr;
        L = 196;
        if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_KNIFE) {
          L = 0x100;
        }
        Goto00(pEm, pTa->Pos_x, pTa->Pos_z, L);
      } else if (pEm->Timer2 == 2) {
        Goto00(pEm, pEm->Neck_point_x, pEm->Neck_point_z, 196);
      }
    }
    if (Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x200)) {
      SET_ROUTINE_2_3_W(pEm, 1);
    }
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x200);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    if (pEm->Move_cnt > (Pl_weapon_kyan[((pEm->Type & PL_TYPE_WEAPON_MASK) - 1) * 3] & 0x7F) && (Key & KEY_AIM_DOWN)) {
      SET_ROUTINE_2_3_W(pEm, 1);
      Aim_dir = 2;
      break;
    }
    if (pEm->Move_cnt > ((Pl_weapon_kyan + 1)[((pEm->Type & PL_TYPE_WEAPON_MASK) - 1) * 3] & 0x7F) &&
        (Key & KEY_AIM_UP)) {
      SET_ROUTINE_2_3_W(pEm, 1);
      Aim_dir = 1;
      return;
    }
    break;
  }
}

void pl_mv05_w1_t1(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  PARTS_W *pP;

  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, (Aim_dir << 1) + 0x70002);
    *(ulong *)&pEm->Limb_no = Swap32((Aim_dir << 1) + 0x70002);
    G.Room_player_flg |= ROOM_PL_AIM_GUN | ROOM_PL_AIM;
  case 1:
    Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x200);
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x200);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
  }
  if ((G.Key_trg & KEY_NEXT_TARGET) && !(Main.Ctrl_flg & CTRL_AIM_MANUAL)) {
    SET_ROUTINE_2_3_W(pEm, 5);
    return;
  }
  if (!(Key & (KEY_AIM | KEY_AIM_OBJ))) {
    SET_ROUTINE_2_3_W(pEm, 3);
    return;
  }
  if ((Key & KEY_AIM_DOWN) && Aim_dir != 2) {
    Aim_dir = 2;
    pEm->Routine_3 = 0;
  }
  if ((Key & KEY_AIM_UP) && Aim_dir != 1) {
    Aim_dir = 1;
    pEm->Routine_3 = 0;
  }
  if (!(Key & (KEY_AIM_UP | KEY_AIM_DOWN)) && Aim_dir != 0) {
    Aim_dir = 0;
    pEm->Routine_3 = 0;
  }
  if (Key & KEY_FIRE) {
    DPRINTF("KEY_ATTACK\n");
    if (Tama_ck_i(0) != -1) {
      SET_ROUTINE_2_3_W(pEm, 2);
      pEm->Be_flg |= BE_SHOVE;
      if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_KNIFE && (Key & KEY_AIM_DOWN)) {
        pEm->Be_flg &= ~BE_DODGE;
      }
      if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
        Pl_mv[pEm->Routine_1](pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
        return;
      }
      return;
    }
    if (G.Key_trg & KEY_FIRE) {
      if (!Tama_decrease_i(0)) {
        SET_ROUTINE_2_3_W(pEm, 4);
      } else {
        pP = pEm->pSin_parts_ptr + 4;
        Snd_se_stad(0x10101, (struct SND_POS *)&pP->Workm.t[0], 0, 0);
      }
    }
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= Pl_weapon_rot[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1] & 0x7F;
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += Pl_weapon_rot[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1] & 0x7F;
  }
}

void pl_mv05_w1_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  long Tmp0;
  long Tmp1;
  PARTS_W *pP;
  char Off = 0;
  char On = 1;
  SVECTOR Spd;
  SVECTOR Pos;

  if (0) {
    Tmp0 = Tmp0 = Tmp0 = Tmp0;
    Tmp1 = Tmp1 = Tmp1 = Tmp1 = Tmp1 = Tmp1 = Tmp1;
  }
  switch (pEm->Routine_3) {
  case 0:
    SET_MOTION_W(pEm, (Aim_dir << 1) + 0x30001);
    pEm->Routine_3 = 1;
    *(ulong *)&pEm->Limb_no = Swap32((Aim_dir << 1) + 0x30001);
  case 1:
    if (pEm->Water && pEm->Water < pEm->Ground - 500 && !(pEm->Move_cnt & 3) && pEm->Move_cnt < 10) {
      pP = pEm->pSin_parts_ptr;
      CompM((MATRIX *)pEm->M, (MATRIX *)pP->M, &pP->Workm);
      Pos.vx = pP->Workm.t[0];
      Pos.vy = pEm->Water;
      Pos.vz = pP->Workm.t[2];
      Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, pEm->Cdir_y - Rnd() * 4), &IDMATRIX, &Spd, 0);
      Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, pEm->Cdir_y + ANG_180 - Rnd() * 4), &IDMATRIX, &Pos, 0);
      Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0x800, Rnd() * 16), &IDMATRIX, &Pos, 0);
      Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, Rnd() * 16), &IDMATRIX, &Pos, 0);
      Spd.vx = ANG_90;
      Spd.vy = 0;
      Spd.vz = 0;
      Esp_call(ESP_BIT(0, 0, 2, ESP_RIPPLE), ESP_MAG_DIR(0x2000, pEm->Cdir_y), &IDMATRIX, &Pos, &Spd);
    }
    ((void (*)(ENEMY_WORK *))pl_mv05_t2_spr[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1])(pEm);
    if (!(Pl_weapon_rot[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1] & 0x80)) {
      Spd_get(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0);
    }
    if (Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x400)) {
      SET_ROUTINE_2_3_W(pEm, 1);
      pEm->Spd_x = 0;
    }
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x400);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    if (!(Pl_weapon_rot[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1] & 0x80)) {
      Add_speedXZ(pEm, 0);
    }
  }
  if (!(Key & (KEY_AIM | KEY_AIM_OBJ)) &&
      pEm->Move_cnt > (((uchar (*)[3])Pl_weapon_kyan)[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][2] & 0x7F)) {
    SET_ROUTINE_2_3_W(pEm, 1);
    return;
  }
}

void pl_mv05_w1_t3(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR Spd;
  SVECTOR Pos;

  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, 0x70000);
    *(ulong *)&pEm->Limb_no = Swap32(0x70000);
    pEm->Spd_x = 0;
    if (pEm->Water && pEm->Water < pEm->Ground - 500) {
      pP = pEm->pSin_parts_ptr;
      CompM((MATRIX *)pEm->M, (MATRIX *)pP->M, &pP->Workm);
      Pos.vx = pP->Workm.t[0];
      Pos.vy = pEm->Water;
      Pos.vz = pP->Workm.t[2];
      Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, pEm->Cdir_y - Rnd() * 4), &IDMATRIX, &Spd, 0);
      Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, pEm->Cdir_y + ANG_180 - Rnd() * 4), &IDMATRIX, &Pos, 0);
      Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0x800, Rnd() * 16), &IDMATRIX, &Pos, 0);
      Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, Rnd() * 16), &IDMATRIX, &Pos, 0);
      Spd.vx = ANG_90;
      Spd.vy = 0;
      Spd.vz = 0;
      Esp_call(ESP_BIT(0, 0, 2, ESP_RIPPLE), ESP_MAG_DIR(0x2000, pEm->Cdir_y), &IDMATRIX, &Pos, &Spd);
    }
  case 1:
    if (Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x10200)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Neck_flg &= ~NECK_FORWARD;
      G.Status_flg &= ~STAT_PL_BUSY;
      G.Status_flg &= ~STAT_STATUS_LOCK;
    }
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x10200);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
  }
}

void pl_mv05_w2_t4(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, 0x70007);
    *(ulong *)&pEm->Limb_no = Swap32(0x70007);
  }
  if (Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x200)) {
    SET_ROUTINE_2_3_W(pEm, 1);
  }
  pEm->Be_flg |= BE_LIMB;
  Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x200);
  Limb_move((struct LIMB_WORK *)pEm, 0x200);
  if (Get_le16(pEm->pNow_seq) & 0xF000) {
    pP = pEm->pSin_parts_ptr + 4;
    Snd_se_stad((((Get_le16(pEm->pNow_seq) & 0xF000) >> 12) - 1) | 0x10100, (struct SND_POS *)&pP->Workm.t[0], 0, 0);
  }
  if ((Get_le16(pEm->pNow_seq) & 0x400) && (pEm->Status_flg & ACT_MAG_LOADED)) {
    if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_MAGNUM) {
      pP = pEm->pSin_parts_ptr + 4;
      Esp_call(ESP_BIT(0, 0, 3, ESP_SHELL), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
    } else {
      Mag_set(pEm);
    }
    pEm->Status_flg &= ~ACT_MAG_LOADED;
  }
  if (Get_le16(pEm->pNow_seq) & 0x200) {
    Tama_decrease_i(1);
    pEm->Status_flg |= ACT_MAG_LOADED;
  }
}

void pl_mv05_w1_t5(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;

  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    pl_mv05_sub(pEm);
    pEm->Be_flg |= BE_LIMB;
    pTg = pEm->pEnemy_ptr;
    if (pTg == pEm) {
      SET_ROUTINE_2_3_W(pEm, 1);
      break;
    }
    pEm->Timer3 = 12;
  case 1:
    pEm->Be_flg |= BE_LIMB;
    pTg = pEm->pEnemy_ptr;
    if (pTg != pEm) {
      Goto00(pEm, pTg->Pos_x, pTg->Pos_z, 216);
    }
    if (Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 16) == 0) {
      SET_ROUTINE_2_3_W(pEm, 1);
    }
    if (pEm->Timer3-- == 0) {
      SET_ROUTINE_2_3_W(pEm, 1);
    }
  }
}

void pl_mv05_sub(ENEMY_WORK *pEm) {
  ulong No;
  ulong i;
  ulong Num;
  ulong Mok;
  GAME_WORK *pG;
  ulong Max;
  ulong W_num;
  ENEMY_WORK **ppEm;
  ulong Ok;
  ulong W_no;
  ENEMY_WORK *pE;
  VECTOR V;

  No = 2;
  i = 0;
  Ok = 0;
  Mok = 0;
  pG = &G;
  Max = G.Em_cnt;
  if (!Max) {
    pEm->pEnemy_ptr = pEm;
    return;
  }
  W_num = 0;
  ppEm = &G.pEnemy[2];
  Num = 0;
  do {
    pE = *ppEm;
    if (pEm->pEnemy_ptr == pE) {
      W_num = No;
    }
    if (pE->Be_flg & BE_ACTIVE) {
      Num++;
    }
    No++;
    ppEm++;
  } while (ppEm != pG->pEnemy_end);
  if (!Num) {
    pEm->pEnemy_ptr = pEm;
    return;
  }
  No = 2;
  if (W_num) {
    No = W_num;
  }
  W_no = No;
  No++;
  if (No == 42) {
    No = 2;
  }
  do {
    pE = G.pEnemy[No];
    if (pE->Be_flg & BE_ACTIVE) {
      Num--;
      V.vx = pE->pSin_parts_ptr[pE->Neck_no].Workm.t[0];
      V.vy = pE->pSin_parts_ptr[pE->Neck_no].Workm.t[1];
      V.vz = pE->pSin_parts_ptr[pE->Neck_no].Workm.t[2];
      if (pE->Life >= 0 && !Goto00_ck(pEm, pE->Pos_x, pE->Pos_z, ANG_90) &&
          !Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[pEm->Neck_no].Workm.t, &V, 0x40, 1) &&
          !(pE->Type & (TYPE_NO_MOVE | TYPE_SCE))) {
        Mok = Ok;
        Ok = No;
      }
    }
    if ((ENEMY_WORK **)G.pEnemy[No] == G.pEnemy_end) {
      No = 2;
    } else {
      No++;
    }
  } while (Num);
  if (!Ok) {
    pEm->pEnemy_ptr = pEm;
    return;
  }
  if (W_no == Ok && Mok) {
    Ok = Mok;
  }
  pEm->pEnemy_ptr = G.pEnemy[Ok];
}

void pl_mv05_w0_t6(ENEMY_WORK *pEm) {
  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, 0x70002);
    *(ulong *)&pEm->Limb_no = Swap32(0x70002);
    pEm->Neck_flg |= NECK_FORWARD;
    Aim_dir = 0;
    pEm->Spd_x = 0;
    pEm->Spd_z = 0;
  case 1:
    Goto00(pEm, pEm->pFace_pos[0], pEm->pFace_pos[2], 0x100);
    Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x200);
    if (pEm->Hokan_flg == 0) {
      SET_ROUTINE_2_3_W(pEm, 1);
    }
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x200);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    break;
  case 2:
    SET_MOTION_W(pEm, 0x70002);
    pEm->Routine_3 = 3;
  case 3:
    Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
  }
}

void pl_mv05_w0_t8(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  PARTS_W *pP;

  pEm->Be_flg |= BE_DODGE_AIM;
  switch (pEm->Routine_3) {
  case 0:
    SET_MOTION_W(pEm, 0x7000D);
    pEm->Routine_3 = 1;
    pEm->Neck_flg |= NECK_FORWARD;
    Aim_dir = 0;
    pEm->Spd_x = 1;
    if (!(Pl_weapon_mot_type[pEm->Type & PL_TYPE_WEAPON_MASK] & 0x80)) {
      SET_MOTION_W(pEm, 0x70011);
      pEm->Spd_x = 0;
    }
  case 1:
    if (pEm->Spd_x) {
      Goto00(pEm, pEm->pFace_pos[0], pEm->pFace_pos[2], 128);
    }
    if (Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200)) {
      pEm->Routine_3 = 2;
      SET_MOTION_W(pEm, 0xF);
      pEm->Spd_x = 0;
      pEm->Timer3 = 15;
      if (!(Pl_weapon_mot_type[pEm->Type & PL_TYPE_WEAPON_MASK] & 0x80)) {
        SET_ROUTINE_2_3_W(pEm, 6);
      }
    }
    break;
  case 2:
    Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x400);
    if (G.Key_trg & KEY_NEXT_TARGET) {
      SET_ROUTINE_2_3_W(pEm, 10);
      break;
    }
    if (!(Key & (KEY_AIM | KEY_AIM_OBJ)) || !pEm->Timer3) {
      SET_ROUTINE_2_3_W(pEm, 10);
      break;
    }
    if (G.Key_trg & (KEY_AIM_UP | KEY_AIM_DOWN)) {
      SET_ROUTINE_2_3_W(pEm, 10);
      break;
    }
    if (Key & KEY_FIRE) {
      if (Tama_ck_i(0) != -1) {
        SET_ROUTINE_2_3_W(pEm, 9);
        pEm->Timer3--;
        break;
      }
      if (G.Key_trg & KEY_FIRE) {
        if (!Tama_decrease_i(0)) {
          SET_ROUTINE_2_3_W(pEm, 10);
        } else {
          pP = pEm->pSin_parts_ptr + 4;
          Snd_se_stad(0x10101, (struct SND_POS *)&pP->Workm.t[0], 0, 0);
        }
      }
    }
    if (Key & KEY_TURN_LEFT) {
      pEm->Cdir_y -= 16;
    }
    if (Key & KEY_TURN_RIGHT) {
      pEm->Cdir_y += 16;
    }
    break;
  }
}

void pl_mv05_w0_t9(ENEMY_WORK *pEm) {
  switch (pEm->Routine_3) {
  case 0:
    SET_MOTION_W(pEm, 0xE);
    pEm->Routine_3 = 1;
  case 1:
    ((void (*)(ENEMY_WORK *))pl_mv05_t2_spr[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1])(pEm);
    if (Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200)) {
      SET_ROUTINE_2_3_W(pEm, 0x208);
      SET_MOTION_W(pEm, 0xF);
    }
  }
}

void pl_mv05_w0_t10(ENEMY_WORK *pEm) {
  switch (pEm->Routine_3) {
  case 0:
    SET_MOTION_W(pEm, 0x10);
    pEm->Routine_3 = 1;
    pEm->Spd_x = 0;
  case 1:
    if (Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200)) {
      SET_ROUTINE_2_3_W(pEm, 1);
    }
  }
}

void *pl_mv05_w2_tbl[11] = {pl_mv05_w1_t0, pl_mv05_w2_t1, pl_mv05_w2_t2, pl_mv05_w1_t3, pl_mv05_w1_t4, pl_mv05_w1_t5, pl_mv05_w0_t6, pl_mv05_w0_t7, pl_mv05_w0_t8, pl_mv05_w0_t9, pl_mv05_w0_t10};

void pl_mv05_w2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  ((PL_WEP_FUNC)pl_mv05_w2_tbl[pEm->Routine_2])(pEm, Kan, Seq, Key);
}

void pl_mv05_w2_t1(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  PARTS_W *pP;
  long Sft;
  short Mot[3] = {3, 6, 9};

  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, Mot[Aim_dir] + 0x70000);
    *(ulong *)&pEm->Limb_no = Swap32(Mot[Aim_dir] + 0x70000);
    G.Room_player_flg |= ROOM_PL_AIM_GUN | ROOM_PL_AIM;
  }
  Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x200);
  pEm->Be_flg |= BE_LIMB;
  Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x200);
  Limb_move((struct LIMB_WORK *)pEm, 0x200);
  if (!(Key & (KEY_AIM | KEY_AIM_OBJ))) {
    SET_ROUTINE_2_3_W(pEm, 3);
    return;
  }
  if ((pEm->Type & PL_TYPE_WEAPON_MASK) != ITEM_GATLING_GUN) {
    if ((Key & KEY_AIM_UP) && Aim_dir != 1) {
      pEm->Routine_3 = 0;
      Aim_dir = 1;
      return;
    }
    if ((Key & KEY_AIM_DOWN) && Aim_dir != 2) {
      pEm->Routine_3 = 0;
      Aim_dir = 2;
      return;
    }
    if (!(Key & (KEY_AIM_UP | KEY_AIM_DOWN)) && Aim_dir != 0) {
      pEm->Routine_3 = 0;
      Aim_dir = 0;
      return;
    }
  }
  if ((G.Key_trg & KEY_NEXT_TARGET) && !(Main.Ctrl_flg & CTRL_AIM_MANUAL)) {
    SET_ROUTINE_2_3_W(pEm, 5);
  }
  if (Key & KEY_FIRE) {
    if (Tama_ck_i(0) != -1) {
      SET_ROUTINE_2_3_W(pEm, 2);
      if ((G.Key_trg & KEY_FIRE) || (Sft = Rnd() & 3, (Rnd() >> Sft) & 1)) {
        pEm->Be_flg |= BE_SHOVE;
        if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
          SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
          Pl_mv[pEm->Routine_1](pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
          return;
        }
      }
      return;
    }
    if (G.Key_trg & KEY_FIRE) {
      if (!Tama_decrease_i(0)) {
        SET_ROUTINE_2_3_W(pEm, 4);
      } else {
        pP = pEm->pSin_parts_ptr + 4;
        Snd_se_stad(0x10101, (struct SND_POS *)&pP->Workm.t[0], 0, 0);
      }
    }
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= 32;
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += 32;
  }
}

void pl_mv05_w2_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  short Mot1[3] = {1, 4, 7};
  short Mot2[3] = {2, 5, 8};
  PARTS_W *pP;

  switch (pEm->Routine_3) {
  case 0:
    SET_MOTION_W(pEm, Mot1[Aim_dir] + 0x70000);
    *(ulong *)&pEm->Limb_no = Swap32(Mot1[Aim_dir] + 0x70000);
    Rumble_ramp(10, 0, PL_RUMBLE((pEm->Type & PL_TYPE_WEAPON_MASK) - 2)[2], 0);
  case 1:
    pEm->Move_no = Mot1[Aim_dir];
    pEm->Hokan_flg = 7;
    pEm->Limb_no = Mot1[Aim_dir];
    pEm->Limb_hokan_flg = 7;
    pEm->Routine_3 = 2;
    pEm->Timer3 = 9;
  case 2:
    Rumble_cont[0] = 1;
    if (pEm->Move_cnt % 3 == 0 && Tama_ck_i(0) == -1) {
      pEm->Routine_3 = 3;
      pEm->Be_flg |= BE_LIMB;
      return;
    }
    G.Room_player_flg |= ROOM_PL_SHOT;
    ((void (*)(ENEMY_WORK *))pl_mv05_t2_spr[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1])(pEm);
    Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x200);
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x200);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    if (!(Key & (KEY_AIM | KEY_AIM_OBJ))) {
      SET_ROUTINE_2_3_W(pEm, 3);
      return;
    }
    if ((Key & KEY_AIM_UP) && Aim_dir != 1) {
      pEm->Routine_3 = 1;
      Aim_dir = 1;
      return;
    }
    if ((Key & KEY_AIM_DOWN) && Aim_dir != 2) {
      pEm->Routine_3 = 1;
      Aim_dir = 2;
      return;
    }
    if (!(Key & (KEY_AIM_UP | KEY_AIM_DOWN)) && Aim_dir != 0) {
      pEm->Routine_3 = 1;
      Aim_dir = 0;
      return;
    }
    if (!(Key & KEY_FIRE)) {
      pEm->Routine_3 = 3;
      return;
    }
    if (pEm->Water && pEm->Water < pEm->Ground - 500 && !(pEm->Move_cnt & 3)) {
      Pl_water(pEm);
    }
    break;
  case 3:
    SET_MOTION_W(pEm, Mot2[Aim_dir] + 0x70000);
    *(ulong *)&pEm->Limb_no = Swap32(Mot2[Aim_dir] + 0x70000);
    pEm->Routine_3 = 4;
  case 4:
    if (Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x200)) {
      SET_ROUTINE_2_3_W(pEm, 1);
    }
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x200);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    if (Key & KEY_FIRE) {
      if (Tama_ck_i(0) != -1) {
        SET_ROUTINE_2_3_W(pEm, 2);
        return;
      }
      if (G.Key_trg & KEY_FIRE) {
        if (!Tama_decrease_i(0)) {
          SET_ROUTINE_2_3_W(pEm, 4);
        } else {
          pP = pEm->pSin_parts_ptr + 4;
          Snd_se_stad(0x10101, (struct SND_POS *)pP->Workm.t, 0, 0);
        }
      }
    }
    break;
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= 8;
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += 8;
  }
}

void pl_mv05_w1_t4(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, 0x7000A);
    *(ulong *)&pEm->Limb_no = Swap32(0x7000A);
  }
  if (Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x200)) {
    SET_ROUTINE_2_3_W(pEm, 1);
  }
  pEm->Be_flg |= BE_LIMB;
  Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x200);
  Limb_move((struct LIMB_WORK *)pEm, 0x200);
  if (Get_le16(pEm->pNow_seq) & 0xF000) {
    pP = pEm->pSin_parts_ptr + 4;
    Snd_se_stad((((Get_le16(pEm->pNow_seq) & 0xF000) >> 12) - 1) | 0x10100, (struct SND_POS *)&pP->Workm.t[0], 0, 0);
  }
  if ((Get_le16(pEm->pNow_seq) & 0x400) && (pEm->Status_flg & ACT_MAG_LOADED)) {
    Mag_set(pEm);
    pEm->Status_flg &= ~ACT_MAG_LOADED;
  }
  if (Get_le16(pEm->pNow_seq) & 0x200) {
    Tama_decrease_i(1);
    pEm->Status_flg |= ACT_MAG_LOADED;
  }
}

void *pl_mv05_w5_tbl[11] = {pl_mv05_w1_t0, pl_mv05_w2_t1, pl_mv05_w5_t2, pl_mv05_w1_t3, pl_mv05_w2_t4, pl_mv05_w1_t5, pl_mv05_w0_t6, pl_mv05_w0_t7, pl_mv05_w0_t8, pl_mv05_w0_t9, pl_mv05_w0_t10};

void pl_mv05_w5(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  ((PL_WEP_FUNC)pl_mv05_w5_tbl[pEm->Routine_2])(pEm, Kan, Seq, Key);
}

void pl_mv05_w5_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  SVECTOR Sv;
  uchar Unused;
  PARTS_W *pP;

  Unused = 2;
  switch (pEm->Routine_3) {
  case 0:
    SET_MOTION(pEm, 1, 0, 7, 0);
    *(ulong *)&pEm->Limb_no = Swap32(ROUTINE(1, 0, 7, 0));
    pEm->Routine_3 = 1;
    pP = pEm->pSin_parts_ptr + 4;
    Snd_se_stad(0x10112, (struct SND_POS *)pP->Workm.t, 0, 0);
    Rumble_ramp(15, 0, PL_RUMBLE((pEm->Type & PL_TYPE_WEAPON_MASK) - 2)[2], 0);
  case 1:
    Gat_lp_st(pEm);
    if (Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x200)) {
      SET_MOTION(pEm, 2, 0, 7, 0);
      *(ulong *)&pEm->Limb_no = Swap32(ROUTINE(2, 0, 7, 0));
      pEm->Routine_3 = 2;
    }
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x200);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    pP = pEm->pSin_parts_ptr + 4;
    if (pEm->Move_cnt % 6 == 0) {
      Sv.vx = -108;
      Sv.vy = 1200;
      Sv.vz = 0;
      Esp_call(ESP_BIT(0, 0, 6, ESP_SMOKE), ESP_MAG_DIR(0x1000, (signed char)Rnd()), &pP->Workm, &Sv, 0);
    }
    if (pEm->Move_cnt % 3 == 0) {
      Sv.vx = -230;
      Sv.vy = 700;
      Sv.vz = 0;
      Esp_call(ESP_BIT(0, 0, 5, ESP_SMOKE), ESP_MAG_DIR(0x1E00, (signed char)Rnd()), &pP->Workm, &Sv, 0);
    }
    break;
  case 2:
    Rumble_cont[0] = 1;
    Gat_lp_st(pEm);
    G.Room_player_flg |= ROOM_PL_SHOT;
    ((void (*)(ENEMY_WORK *))pl_mv05_t2_spr[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1])(pEm);
    Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x200);
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x200);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    if (!(Key & (KEY_AIM | KEY_AIM_OBJ))) {
      SET_ROUTINE_2_3_W(pEm, 3);
      pP = pEm->pSin_parts_ptr + 4;
      Snd_se_stad(0x10113, (struct SND_POS *)pP->Workm.t, 0, 0);
      return;
    }
    if (!(Key & KEY_FIRE)) {
      pEm->Routine_3 = 3;
      return;
    }
    if (pEm->Water && pEm->Water < pEm->Ground - 500 && !(pEm->Move_cnt & 3)) {
      Pl_water(pEm);
    }
    break;
  case 3:
    SET_MOTION(pEm, 4, 0, 7, 0);
    *(ulong *)&pEm->Limb_no = Swap32(ROUTINE(4, 0, 7, 0));
    pEm->Routine_3 = 4;
    pEm->Spd_x = 0;
    pP = pEm->pSin_parts_ptr + 4;
    Snd_se_stad(0x10113, (struct SND_POS *)pP->Workm.t, 0, 0);
  case 4:
    if (Joint_move(pEm, (ulong)PL->pWep_kan_t_ptr, (ulong)PL->pWep_seq_t_ptr, 0x200)) {
      SET_ROUTINE_2_3_W(pEm, 1);
    }
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)PL, PL->pWep_limb_kan_t_ptr, PL->pWep_limb_seq_t_ptr, 0x200);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    if (Key & KEY_FIRE) {
      SET_ROUTINE_2_3(pEm, 2, 1);
      return;
    }
    break;
  case 5:
    break;
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= 8;
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += 8;
  }
}

short G_rot_data_z[20] = {0, 67, 134, 201, 268, 268, 268, 268, 268, 268, 268, 268, 268, 268, 268, 201, 134, 67, 0, -0x8000};
short Plw10_rot_data_z[12] = {0, -199, -663, -1191, -1760, -2393, -2955, -3322, -3591, -3915, 0, -0x8000};

void G_rot(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  if ((pEm->Type & PL_TYPE_WEAPON_MASK) < ITEM_G_LAUNCHER_GRENADE ||
      (pEm->Type & PL_TYPE_WEAPON_MASK) > ITEM_G_LAUNCHER_FREEZE) {
    return;
  }
  pP = pEm->pSin_parts_ptr + 22;
  if (pP->Timer3 != 0xFF) {
    pP->Cdir_z = G_rot_data_z[pP->Timer2];
    if ((ushort)pP->Cdir_z == 0x8000) {
      pP->Cdir_z = 0;
      pP->Timer3 = 0xFF;
    } else {
      pP->Timer2++;
      RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
    }
  }
}

void Plw10_rot(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_WESTERN_CUSTOM) {
    pP = pEm->pSin_parts_ptr + 22;
    if (pP->Timer3 != 0xFF) {
      pP->Cdir_z = Plw10_rot_data_z[pP->Timer2];
      if ((ushort)pP->Cdir_z == 0x8000) {
        pP->Cdir_z = 0;
        pP->Timer3 = 0xFF;
      } else {
        pP->Timer2++;
        RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
      }
    }
  }
}

void Gat_lp_st(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  pP = pEm->pSin_parts_ptr + 22;
  pP->Timer2 = 1;
}

void Gat_rot(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_GATLING_GUN) {
    pP = pEm->pSin_parts_ptr + 22;
    if (pP->Timer2 == 0) {
      pP->Timer3 -= 8;
      if (pP->Timer3 < 0) {
        pP->Timer3 = 0;
      }
    } else {
      pP->Timer3 += 32;
      if (pP->Timer3 > 0x200) {
        pP->Timer3 = 0x200;
      }
    }
    pP->Cdir_y += pP->Timer3;
    RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
    pP->Timer2 = 0;
  }
}

void pl_w01_t2_move(ENEMY_WORK *pEm) {
  if (Get_le16(pEm->pNow_seq) & 0xF000) {
    PARTS_W *pP;

    pP = pEm->pSin_parts_ptr + 4;
    Snd_se_stad((((Get_le16(pEm->pNow_seq) & 0xF000) >> 12) - 1) | 0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
  }
}

void pl_w02_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar W;
  SVECTOR Spd;

  if (pEm->Move_cnt == 0) {
    pP = pEm->pSin_parts_ptr + 4;
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Weapon_at_ck_obj(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Tama_ck_i(1);
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Spd.vx = 100;
    Spd.vy = 150;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SHELL), ESP_MAG_DIR(0x800, (ushort)pEm->Cdir_y + ANG_90), &pP->Workm, &Spd, 0);
    Spd.vx = 100;
    Spd.vy = 450;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Spd.vx = 100;
    Spd.vy = 350;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Spd, 0);
    Game.Plight_flg = 1;
  }
}

void pl_w04_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar W;
  short *pEsp;
  SVECTOR Spd;
  SVECTOR Rot;

  pP = pEm->pSin_parts_ptr + 4;
  if (pEm->Move_cnt == 0) {
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Weapon_at_ck_obj(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Tama_ck_i(1);
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Spd.vx = 100;
    Spd.vy = 1500;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x2800, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 100;
    Spd.vy = 1930;
    Spd.vz = 0;
    Rot.vx = 0;
    Rot.vy = 0;
    Rot.vz = -ANG_90;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x2400, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 130;
    Spd.vy = 1000;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x2D00, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 130;
    Spd.vy = 1600;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 7, ESP_SMOKE), ESP_MAG_DIR(0x3400, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 100;
    Spd.vy = 1300;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 9, ESP_MUZZLE), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Spd.vx = 100;
    Spd.vy = 1700;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 9, ESP_MUZZLE), ESP_MAG_DIR(0x1300, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Game.Plight_flg = 1;
  }
  if (pEm->Move_cnt == 1) {
    Spd.vx = 100;
    Spd.vy = 1930;
    Spd.vz = -200;
    Rot.vx = ((char)Rnd() >> 1) - 140;
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 1) - ANG_90;
    Esp_call(ESP_BIT(0, 0, 0xA, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0x1000, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 100;
    Spd.vy = 1930;
    Spd.vz = 200;
    Rot.vx = ((char)Rnd() >> 1) + 140;
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 1) - ANG_90;
    Esp_call(ESP_BIT(0, 0, 0xA, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0x1000, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 300;
    Spd.vy = 1930;
    Spd.vz = 0;
    Rot.vx = (char)Rnd() >> 1;
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 1) - 1164;
    Esp_call(ESP_BIT(0, 0, 0xA, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0x1000, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = -100;
    Spd.vy = 1930;
    Spd.vz = 0;
    Rot.vx = (char)Rnd() >> 1;
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 1) - 884;
    Esp_call(ESP_BIT(0, 0, 0xA, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0x1000, 0), &pP->Workm, &Spd, &Rot);
  }
  if (pEm->Move_cnt == 1 || pEm->Move_cnt == 2) {
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
  }
  if (Get_le16(pEm->pNow_seq) & 0xF000) {
    Snd_se_stad((((Get_le16(pEm->pNow_seq) & 0xF000) >> 12) - 1) | 0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    Spd.vx = 157;
    Spd.vy = 490;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 2, ESP_SHELL), ESP_MAG_DIR(0xB00, (ushort)pEm->Cdir_y + ANG_90), &pP->Workm, &Spd, 0);
    Spd.vx = 200;
    Spd.vy = 510;
    Spd.vz = 0;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = 20;
      pEsp[9] = -40;
    }
  }
}

void pl_w05_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar W;
  SVECTOR Spd;
  SVECTOR Rot;

  pP = pEm->pSin_parts_ptr + 4;
  if (pEm->Move_cnt == 0) {
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Weapon_at_ck_obj(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Tama_ck_i(1);
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Spd.vx = 100;
    Spd.vy = 540;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1800, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 100;
    Spd.vy = 830;
    Spd.vz = 0;
    Rot.vx = 0;
    Rot.vy = 0;
    Rot.vz = -ANG_90;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 100;
    Spd.vy = 300;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1A00, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 150;
    Spd.vy = 600;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 7, ESP_SMOKE), ESP_MAG_DIR(0x1E00, 0), &pP->Workm, &Spd, 0);
    Game.Plight_flg = 1;
  }
  if (pEm->Move_cnt == 1) {
    Spd.vx = 150;
    Spd.vy = 830;
    Spd.vz = -100;
    Rot.vx = ((char)Rnd() >> 2) - 130;
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 2) - ANG_90;
    Esp_call(ESP_BIT(0, 0, 0xB, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0x1000, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 150;
    Spd.vy = 830;
    Spd.vz = 100;
    Rot.vx = ((char)Rnd() >> 2) + 130;
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 2) - ANG_90;
    Esp_call(ESP_BIT(0, 0, 0xB, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0x1000, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 250;
    Spd.vy = 830;
    Spd.vz = 0;
    Rot.vx = (char)Rnd() >> 2;
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 2) - 1154;
    Esp_call(ESP_BIT(0, 0, 0xB, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0x1000, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 50;
    Spd.vy = 830;
    Spd.vz = 0;
    Rot.vx = (char)Rnd() >> 2;
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 2) - 894;
    Esp_call(ESP_BIT(0, 0, 0xB, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0x1000, 0), &pP->Workm, &Spd, &Rot);
  }
}

void pl_w06_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar W;
  PARTS_W *pP2;
  SVECTOR Spd;

  pP2 = pP2;
  pP = pEm->pSin_parts_ptr + 4;
  if (pEm->Move_cnt == 0) {
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    Tama_ck_i(1);
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Spd.vx = 150;
    Spd.vy = 600;
    Spd.vz = 0;
    Esp_call(ESP_BIT(1, 0, 4, ESP_SHELL), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Spd.vx = 150;
    Spd.vy = 1300;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x2800, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 150;
    Spd.vy = 1100;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x3000, 0), &pP->Workm, &Spd, 0);
    Game.Plight_flg = 1;
  }
  if (pEm->Move_cnt == 10) {
    pP2 = pEm->pSin_parts_ptr + 22;
    *(short *)&pP2->Timer0 = 0;
    *(char *)&pP2->Timer2 = 0;
    pP2->Timer3 = 0;
  }
  if (Get_le16(pEm->pNow_seq) & 0xF000) {
    short *pEsp;

    Snd_se_stad((((Get_le16(pEm->pNow_seq) & 0xF000) >> 12) - 1) | 0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    Spd.vx = 220;
    Spd.vy = 138;
    Spd.vz = 0;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = 20;
      pEsp[9] = -40;
    }
  }
}

void pl_w07_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar W;
  PARTS_W *pP2;
  SVECTOR Spd;

  pP2 = pP2;
  pP = pEm->pSin_parts_ptr + 4;
  if (pEm->Move_cnt == 0) {
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Tama_ck_i(1);
    Spd.vx = 150;
    Spd.vy = 600;
    Spd.vz = 0;
    Esp_call(ESP_BIT(1, 0, 7, ESP_SHELL), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Spd.vx = 150;
    Spd.vy = 1300;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x2800, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 150;
    Spd.vy = 1100;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x3000, 0), &pP->Workm, &Spd, 0);
    Game.Plight_flg = 1;
  }
  if (pEm->Move_cnt == 10) {
    pP2 = pEm->pSin_parts_ptr + 22;
    *(short *)&pP2->Timer0 = 0;
    *(char *)&pP2->Timer2 = 0;
    pP2->Timer3 = 0;
  }
  if (Get_le16(pEm->pNow_seq) & 0xF000) {
    short *pEsp;

    Snd_se_stad((((Get_le16(pEm->pNow_seq) & 0xF000) >> 12) - 1) | 0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    Spd.vx = 220;
    Spd.vy = 138;
    Spd.vz = 0;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = 20;
      pEsp[9] = -40;
    }
  }
}

void pl_w08_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar W;
  PARTS_W *pP2;
  SVECTOR Spd;

  pP2 = pP2;
  pP = pEm->pSin_parts_ptr + 4;
  if (pEm->Move_cnt == 0) {
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    Tama_ck_i(1);
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Spd.vx = 150;
    Spd.vy = 600;
    Spd.vz = 0;
    Esp_call(ESP_BIT(1, 0, 8, ESP_SHELL), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Spd.vx = 150;
    Spd.vy = 1300;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x2800, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 150;
    Spd.vy = 1100;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x3000, 0), &pP->Workm, &Spd, 0);
    Game.Plight_flg = 1;
  }
  if (pEm->Move_cnt == 10) {
    pP2 = pEm->pSin_parts_ptr + 22;
    *(short *)&pP2->Timer0 = 0;
    *(char *)&pP2->Timer2 = 0;
    pP2->Timer3 = 0;
  }
  if (Get_le16(pEm->pNow_seq) & 0xF000) {
    short *pEsp;

    Snd_se_stad((((Get_le16(pEm->pNow_seq) & 0xF000) >> 12) - 1) | 0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    Spd.vx = 220;
    Spd.vy = 138;
    Spd.vz = 0;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = 20;
      pEsp[9] = -40;
    }
  }
}

void pl_w09_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar W;
  PARTS_W *pP2;
  SVECTOR Spd;

  pP2 = pP2;
  pP = pEm->pSin_parts_ptr + 4;
  if (pEm->Move_cnt == 0) {
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    Tama_ck_i(1);
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Spd.vx = 150;
    Spd.vy = 600;
    Spd.vz = 0;
    Esp_call(ESP_BIT(2, 0, 9, ESP_SHELL), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Spd.vx = 150;
    Spd.vy = 1300;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x2800, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 150;
    Spd.vy = 1100;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x3000, 0), &pP->Workm, &Spd, 0);
    Game.Plight_flg = 1;
  }
  if (pEm->Move_cnt == 10) {
    pP2 = pEm->pSin_parts_ptr + 22;
    *(short *)&pP2->Timer0 = 0;
    *(char *)&pP2->Timer2 = 0;
    pP2->Timer3 = 0;
  }
  if (Get_le16(pEm->pNow_seq) & 0xF000) {
    short *pEsp;

    Snd_se_stad((((Get_le16(pEm->pNow_seq) & 0xF000) >> 12) - 1) | 0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    Spd.vx = 220;
    Spd.vy = 138;
    Spd.vz = 0;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = 20;
      pEsp[9] = -40;
    }
  }
}

void pl_w0a_t2_move(ENEMY_WORK *pEm) {
  short *pEsp;
  uchar W;
  PARTS_W *pP;
  short Cnt;
  SVECTOR Spd;

  if (pEm->Move_cnt == 0) {
    pP = pEm->pSin_parts_ptr + 4;
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Cnt = Tama_ck_i(1);
    switch (Cnt % 4) {
    case 0:
      Spd.vx = 362;
      Spd.vy = 1100;
      Spd.vz = -56;
      break;
    case 1:
      Spd.vx = 392;
      Spd.vy = 1100;
      Spd.vz = 91;
      break;
    case 2:
      Spd.vx = 189;
      Spd.vy = 1100;
      Spd.vz = -56;
      break;
    case 3:
      Spd.vx = 189;
      Spd.vy = 1100;
      Spd.vz = 91;
      break;
    }
    Esp_call(ESP_BIT(1, 0, 5, ESP_SHELL), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Spd.vx = 380;
    Spd.vy = 1200;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x3800, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 380;
    Spd.vy = 800;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x5000, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 220;
    Spd.vy = 0;
    Spd.vz = 0;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x3000, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = 5;
      pEsp[9] = -80;
    }
    Spd.vx = 220;
    Spd.vy = -1000;
    Spd.vz = 0;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x3000, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = 5;
      pEsp[9] = -80;
    }
    Game.Plight_flg = 1;
  }
  G.Status_flg &= ~STAT_PL_BUSY;
}

void pl_w0b_t2_move(ENEMY_WORK *pEm) {
  short *pEsp;
  ulong Cnt;
  uchar W;
  PARTS_W *pP;
  SVECTOR Spd;
  SVECTOR Rot;

  pP = pEm->pSin_parts_ptr + 4;
  Cnt = pEm->Move_cnt % 3;
  if (Cnt == 0) {
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Weapon_at_ck_obj(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    Spd.vx = -108;
    Spd.vy = 1320;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1800, 0), &pP->Workm, &Spd, 0);
    Spd.vx = -108;
    Spd.vy = 1550;
    Spd.vz = 0;
    Rot.vx = 0;
    Rot.vy = 0;
    Rot.vz = -ANG_90;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x1800, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = -400;
    Spd.vy = 150;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0xC, ESP_SHELL), ESP_MAG_DIR(0x800, (ushort)pEm->Cdir_y - ANG_90), &pP->Workm, &Spd, 0);
    Spd.vx = -230;
    Spd.vy = 700;
    Spd.vz = 0;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 5, ESP_SMOKE), ESP_MAG_DIR(0x1E00, (char)Rnd()), &pP->Workm, &Spd, 0);
    Game.Plight_flg = 1;
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
  }
  if (pEm->Move_cnt % 6 == 0) {
    Spd.vx = -108;
    Spd.vy = 1200;
    Spd.vz = 0;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 6, ESP_SMOKE), ESP_MAG_DIR(0x1000, (char)Rnd()), &pP->Workm, &Spd, 0);
  }
  if (Cnt == 1) {
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
  }
}

void pl_w0c_t2_move(ENEMY_WORK *pEm) {
  short *pEsp;
  PARTS_W *pP;
  uchar W;
  SVECTOR Spd;

  if (pEm->Move_cnt == 0) {
    pP = pEm->pSin_parts_ptr + 4;
    pl_bow_init(pEm);
    Tama_ck_i(1);
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Spd.vx = 190;
    Spd.vy = 792;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x2800, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 190;
    Spd.vy = 492;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x2400, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 190;
    Spd.vy = 892;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 7, ESP_SMOKE), ESP_MAG_DIR(0x3000, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 151;
    Spd.vy = 350;
    Spd.vz = 0;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = -20;
      pEsp[9] = -20;
      pEsp[10] = -20;
    }
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = -20;
      pEsp[9] = -20;
      pEsp[10] = 20;
    }
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = -30;
      pEsp[9] = -30;
      pEsp[10] = -30;
    }
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = -30;
      pEsp[9] = -30;
      pEsp[10] = 30;
    }
    Game.Plight_flg = 1;
  }
}

void pl_w0d_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar W;
  SVECTOR Spd;

  if (pEm->Move_cnt == 0) {
    pP = pEm->pSin_parts_ptr + 4;
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Weapon_at_ck_obj(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Tama_ck_i(1);
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Spd.vx = 100;
    Spd.vy = 150;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SHELL), ESP_MAG_DIR(0x800, (ushort)pEm->Cdir_y + ANG_90), &pP->Workm, &Spd, 0);
    Spd.vx = 95;
    Spd.vy = 600;
    Spd.vz = 32;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1300, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Spd.vx = 95;
    Spd.vy = 500;
    Spd.vz = 32;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Game.Plight_flg = 1;
  }
}

void pl_w0e_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar W;
  short *pEsp;
  SVECTOR Spd;
  SVECTOR Rot;

  pP = pEm->pSin_parts_ptr + 4;
  if (pEm->Move_cnt == 0 || pEm->Move_cnt == 4 || pEm->Move_cnt == 7) {
    Spd.vx = 190;
    Spd.vy = 1300;
    Spd.vz = 20;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1200, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 190;
    Spd.vy = 1600;
    Spd.vz = 20;
    Rot.vx = 0;
    Rot.vy = 0;
    Rot.vz = -ANG_90;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x1200, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 390;
    Spd.vy = 1320;
    Spd.vz = 20;
    Rot.vx = -ANG_90;
    Rot.vy = ANG_135;
    Rot.vz = 0;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0xC00, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 100;
    Spd.vy = 1320;
    Spd.vz = -100;
    Rot.vx = -ANG_45;
    Rot.vy = ANG_45;
    Rot.vz = -0x300;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0xC00, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 100;
    Spd.vy = 1320;
    Spd.vz = 140;
    Rot.vx = ANG_45;
    Rot.vy = -ANG_45;
    Rot.vz = -0x300;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0xC00, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 218;
    Spd.vy = 389;
    Spd.vz = -38;
    Esp_call(ESP_BIT(0, 0, 1, ESP_SHELL), ESP_MAG_DIR(0x800, (ushort)pEm->Cdir_y + ANG_90), &pP->Workm, &Spd, 0);
    Spd.vx = 190;
    Spd.vy = 1300;
    Spd.vz = 20;
    Esp_call(ESP_BIT(0, 0, 6, ESP_SMOKE), ESP_MAG_DIR(0x1000, (char)Rnd()), &pP->Workm, &Spd, 0);
    Spd.vx = 218;
    Spd.vy = 389;
    Spd.vz = -38;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 6, ESP_SMOKE), ESP_MAG_DIR(0x1000, (char)Rnd()), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = 20;
      pEsp[9] = -40;
    }
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Weapon_at_ck_obj(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Tama_ck_i(1);
    Game.Plight_flg = 1;
  }
}

void pl_w0f_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar W;
  short *pEsp;
  SVECTOR Spd;
  SVECTOR Rot;

  if (pEm->Move_cnt % 3 == 0) {
    pP = pEm->pSin_parts_ptr + 4;
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Weapon_at_ck_obj(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    Tama_ck_i(1);
    Spd.vx = 190;
    Spd.vy = 1300;
    Spd.vz = 20;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1200, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 190;
    Spd.vy = 1600;
    Spd.vz = 20;
    Rot.vx = 0;
    Rot.vy = 0;
    Rot.vz = -ANG_90;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x1200, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 390;
    Spd.vy = 1320;
    Spd.vz = 20;
    Rot.vx = -ANG_90;
    Rot.vy = ANG_135;
    Rot.vz = 0;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0xC00, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 100;
    Spd.vy = 1320;
    Spd.vz = -100;
    Rot.vx = -ANG_45;
    Rot.vy = ANG_45;
    Rot.vz = -0x300;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0xC00, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 100;
    Spd.vy = 1320;
    Spd.vz = 140;
    Rot.vx = ANG_45;
    Rot.vy = -ANG_45;
    Rot.vz = -0x300;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0xC00, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 218;
    Spd.vy = 389;
    Spd.vz = -38;
    Esp_call(ESP_BIT(0, 0, 1, ESP_SHELL), ESP_MAG_DIR(0x800, (ushort)pEm->Cdir_y + ANG_90), &pP->Workm, &Spd, 0);
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Game.Plight_flg = 1;
  }
  if (pEm->Move_cnt % 6 == 0) {
    Spd.vx = 190;
    Spd.vy = 1300;
    Spd.vz = 20;
    Esp_call(ESP_BIT(0, 0, 6, ESP_SMOKE), ESP_MAG_DIR(0x1000, (char)Rnd()), &pP->Workm, &Spd, 0);
    Spd.vx = 218;
    Spd.vy = 389;
    Spd.vz = -38;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 6, ESP_SMOKE), ESP_MAG_DIR(0x1000, (char)Rnd()), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = 20;
      pEsp[9] = -40;
    }
  }
}

void pl_w10_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar W;
  PARTS_W *pP2;
  short *pEsp;
  SVECTOR Spd;
  SVECTOR Rot;

  pP2 = pP2;
  pP = pEm->pSin_parts_ptr + 4;
  if (pEm->Move_cnt == 0) {
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Weapon_at_ck_obj(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Tama_ck_i(1);
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Spd.vx = 80;
    Spd.vy = 831;
    Spd.vz = 13;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x2000, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 80;
    Spd.vy = 1031;
    Spd.vz = 13;
    Rot.vx = 0;
    Rot.vy = 0;
    Rot.vz = -ANG_90;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x1F00, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 80;
    Spd.vy = 420;
    Spd.vz = 13;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x2500, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 80;
    Spd.vy = 931;
    Spd.vz = 13;
    Esp_call(ESP_BIT(0, 0, 7, ESP_SMOKE), ESP_MAG_DIR(0x2D00, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 80;
    Spd.vy = 731;
    Spd.vz = 13;
    Esp_call(ESP_BIT(0, 0, 9, ESP_MUZZLE), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Spd.vx = 80;
    Spd.vy = 981;
    Spd.vz = 13;
    Esp_call(ESP_BIT(0, 0, 9, ESP_MUZZLE), ESP_MAG_DIR(0x1300, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Game.Plight_flg = 1;
  }
  if (pEm->Move_cnt == 1) {
    Spd.vx = 80;
    Spd.vy = 1031;
    Spd.vz = -187;
    Rot.vx = ((char)Rnd() >> 1) - 160;
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 1) - ANG_90;
    Esp_call(ESP_BIT(0, 0, 0xA, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0xE00, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 80;
    Spd.vy = 1031;
    Spd.vz = 213;
    Rot.vx = ((char)Rnd() >> 1) + 160;
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 1) - ANG_90;
    Esp_call(ESP_BIT(0, 0, 0xA, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0xE00, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 280;
    Spd.vy = 1031;
    Spd.vz = 13;
    Rot.vx = ((char)Rnd() >> 1);
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 1) - 1184;
    Esp_call(ESP_BIT(0, 0, 0xA, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0xE00, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = -120;
    Spd.vy = 1031;
    Spd.vz = 13;
    Rot.vx = ((char)Rnd() >> 1);
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 1) - 864;
    Esp_call(ESP_BIT(0, 0, 0xA, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0xE00, 0), &pP->Workm, &Spd, &Rot);
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
  }
  if (Get_le16(pEm->pNow_seq) & 0xF000) {
    Snd_se_stad((((Get_le16(pEm->pNow_seq) & 0xF000) >> 12) - 1) | 0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    Spd.vx = 80;
    Spd.vy = 260;
    Spd.vz = 13;
    Esp_call(ESP_BIT(0, 0, 2, ESP_SHELL), ESP_MAG_DIR(0xB00, (ushort)pEm->Cdir_y + ANG_180), &pP->Workm, &Spd, 0);
    Spd.vx = 80;
    Spd.vy = 260;
    Spd.vz = 13;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = 20;
      pEsp[9] = -40;
    }
  }
  if (pEm->Move_cnt == 9) {
    pP2 = pEm->pSin_parts_ptr + 22;
    *(short *)&pP2->Timer0 = 0;
    *(char *)&pP2->Timer2 = 0;
    pP2->Timer3 = 0;
    Rumble_pulse(2, 0);
    Rumble_set(6, 150, 0);
  }
}

void pl_w11_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar W;
  SVECTOR Spd;
  SVECTOR Dsv;

  if (pEm->Move_cnt == 0) {
    pP = pEm->pSin_parts_ptr + 4;
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Weapon_at_ck_obj(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Tama_ck_i(1);
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Spd.vx = 100;
    Spd.vy = 150;
    Spd.vz = 0;
    Esp_call(ESP_BIT(4, 0, 0, ESP_SHELL), ESP_MAG_DIR(0x800, (ushort)pEm->Cdir_y + ANG_90), &pP->Workm, &Spd, 0);
    Spd.vx = 100;
    Spd.vy = 450;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1600, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Spd.vx = 100;
    Spd.vy = 730;
    Spd.vz = 0;
    Dsv.vx = 0;
    Dsv.vy = 0;
    Dsv.vz = -ANG_90;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Spd, &Dsv);
    Spd.vx = 100;
    Spd.vy = 350;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1400, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 150;
    Spd.vy = 650;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1800, 0), &pP->Workm, &Spd, 0);
    Game.Plight_flg = 1;
  }
}

void pl_w13_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar W;
  short *pEsp;
  SVECTOR Spd;
  SVECTOR Rot;

  pP = pEm->pSin_parts_ptr + 4;
  if (pEm->Move_cnt == 0) {
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Weapon_at_ck_obj(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
    Tama_ck_i(1);
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Spd.vx = 100;
    Spd.vy = 1500;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x2E00, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 100;
    Spd.vy = 1930;
    Spd.vz = 0;
    Rot.vx = 0;
    Rot.vy = 0;
    Rot.vz = -ANG_90;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x2600, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 130;
    Spd.vy = 1000;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0x23, ESP_SMOKE), ESP_MAG_DIR(0x2400, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 130;
    Spd.vy = 1000;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x2400, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 130;
    Spd.vy = 1300;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 7, ESP_SMOKE), ESP_MAG_DIR(0x2D00, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 130;
    Spd.vy = 1900;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 7, ESP_SMOKE), ESP_MAG_DIR(0x3400, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 100;
    Spd.vy = 1600;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 9, ESP_MUZZLE), ESP_MAG_DIR(0x1400, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Spd.vx = 100;
    Spd.vy = 1900;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 9, ESP_MUZZLE), ESP_MAG_DIR(0x1B00, pEm->Cdir_y), &pP->Workm, &Spd, 0);
    Game.Plight_flg = 1;
  }
  if (pEm->Move_cnt == 1) {
    Spd.vx = 100;
    Spd.vy = 1930;
    Spd.vz = -300;
    Rot.vx = ((char)Rnd() >> 1) - 160;
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 1) - ANG_90;
    Esp_call(ESP_BIT(0, 0, 0xA, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0x1300, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 100;
    Spd.vy = 1930;
    Spd.vz = 300;
    Rot.vx = ((char)Rnd() >> 1) + 160;
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 1) - ANG_90;
    Esp_call(ESP_BIT(0, 0, 0xA, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0x1300, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = 400;
    Spd.vy = 1930;
    Spd.vz = 0;
    Rot.vx = ((char)Rnd() >> 1);
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 1) - 1184;
    Esp_call(ESP_BIT(0, 0, 0xA, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0x1300, 0), &pP->Workm, &Spd, &Rot);
    Spd.vx = -200;
    Spd.vy = 1930;
    Spd.vz = 0;
    Rot.vx = ((char)Rnd() >> 1);
    Rot.vy = 0;
    Rot.vz = ((char)Rnd() >> 1) - 864;
    Esp_call(ESP_BIT(0, 0, 0xA, ESP_MUZZLE), ESP_MAG_DIR((char)Rnd() + 0x1300, 0), &pP->Workm, &Spd, &Rot);
  }
  if (pEm->Move_cnt == 1 || pEm->Move_cnt == 2) {
    Weapon_at_ck(&pP->Workm, Aim_dat_tbl[pEm->Id], pEm->Type & PL_TYPE_WEAPON_MASK);
  }
  if (Get_le16(pEm->pNow_seq) & 0xF000) {
    Snd_se_stad((((Get_le16(pEm->pNow_seq) & 0xF000) >> 12) - 1) | 0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    Spd.vx = 157;
    Spd.vy = 490;
    Spd.vz = 0;
    Esp_call(ESP_BIT(5, 0, 2, ESP_SHELL), ESP_MAG_DIR(0xB00, (ushort)pEm->Cdir_y + ANG_90), &pP->Workm, &Spd, 0);
    Spd.vx = 200;
    Spd.vy = 510;
    Spd.vz = 0;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = 20;
      pEsp[9] = -40;
    }
  }
  G.Status_flg &= ~STAT_PL_BUSY;
}

void pl_w14_t2_move(ENEMY_WORK *pEm) {
  short *pEsp;
  PARTS_W *pP;
  uchar W;
  SVECTOR Spd;

  if (pEm->Move_cnt == 0) {
    pP = pEm->pSin_parts_ptr + 4;
    pl_bow_init(pEm);
    Tama_ck_i(1);
    Snd_se_stad(0x10100, (struct SND_POS *)pP->Workm.t, 0, 0);
    G.Room_player_flg |= ROOM_PL_SHOT;
    W = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
    Rumble_pulse(PL_RUMBLE(W)[0], 0);
    Rumble_set(PL_RUMBLE(W)[1], PL_RUMBLE(W)[2], 0);
    Rumble_ramp(PL_RUMBLE(W)[5], PL_RUMBLE(W)[3], PL_RUMBLE(W)[4], PL_RUMBLE(W)[1]);
    Spd.vx = 190;
    Spd.vy = 792;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x2800, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 190;
    Spd.vy = 492;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 190;
    Spd.vy = 1192;
    Spd.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1D00, 0), &pP->Workm, &Spd, 0);
    Spd.vx = 151;
    Spd.vy = 350;
    Spd.vz = 0;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x600, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = -20;
      pEsp[9] = -20;
      pEsp[10] = -20;
    }
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x600, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = -20;
      pEsp[9] = -20;
      pEsp[10] = 20;
    }
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0xD00, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = -30;
      pEsp[9] = -30;
      pEsp[10] = -30;
    }
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0xD00, 0), &pP->Workm, &Spd, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = -30;
      pEsp[9] = -30;
      pEsp[10] = 30;
    }
    Game.Plight_flg = 1;
  }
}

void Plw_load(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar *pTop;
  uchar *pHed;
  PARTS_W *pP0;
  uchar *pLoad;
  uchar *pTmd;
  ulong n;
  ulong i;
  long a;
  long b;
  ulong Old;
  long X;
  long Y;

  pTop = (uchar *)pPl_emd_top;
  pP = (PARTS_W *)pTop;
  pP0 = pP;
  pTop += 0x2f0;
  pLoad = pTop;
  Plw_name[0x11] = '0';
  Plw_name[0x12] = '0';
  Plw_name[0x14] = '0';
  Plw_name[0x15] = '0';
  if (pEm->Id >= 8) {
    Plw_name[0x12] = '8';
  }
  if (pEm->Id == 9) {
    Plw_name[0x12] = '9';
  }
  if (pEm->Id == 10) {
    Plw_name[0x12] = 'a';
  }
  Plw_name[0x14] += (uchar)pEm->Type / 16;
  if ((uchar)pEm->Type % 16 < 10) {
    Plw_name[0x15] += (uchar)pEm->Type % 16;
  } else {
    Plw_name[0x15] = 'a';
    Plw_name[0x15] += (uchar)pEm->Type % 16 - 10;
  }
  File_load(Plw_name, pLoad);
  pHed = pLoad + Get_le32(pLoad);
  n = Get_le32(&pTop[4] + Get_le32(pHed + 0x1c));
  i = pEm->Parts_num;
  pEm->Parts_num += n;
  pEm->pSub0_seq_t_ptr = (ulong *)(pTop + Get_le32(pHed));
  pEm->pSub0_kan_t_ptr = (ulong *)(pTop + Get_le32(pHed + 4));
  X = ((pEm->Tpage - 0x10) << 6) + 100;
  Y = 480;
  a = 240;
  b = pEm->Clut + 481;
  Gxt_tim_clut_load((long *)(pTop + Get_le32(pHed + 0x20)), GetClut(a, b) | 0x8000);
  Gxt_vram_load_pos((long)(pTop + Get_le32(pHed + 0x20)), 0, 0, X, Y, 1, 1, GetClut(a, b));
  Tmd_swap((ulong)(pTop + Get_le32(pHed + 0x1c)));
  Mapping_tmd((ulong)(pTop + Get_le32(pHed + 0x1c)), pEm->Tpage, pEm->Clut);
  PL->pWep_limb_seq_t_ptr = (ulong *)(pTop + Get_le32(pHed + 8));
  PL->pWep_limb_kan_t_ptr = (ulong *)(pTop + Get_le32(pHed + 0xc));
  PL->pLimb_len = (ulong *)(pTop + Get_le32(pHed + 0x10));
  Limb_len_conv((short *)PL->pLimb_len);
  PL->pWep_seq_t_ptr = (ulong *)(pTop + Get_le32(pHed + 0x14));
  PL->pWep_kan_t_ptr = (ulong *)(pTop + Get_le32(pHed + 0x18));
  pTmd = &pTop[8] + Get_le32(pHed + 0x1c);
  do {
    pP->Be_flg2 = 0;
    pP->pSuper = &IDMATRIX;
    pP->Pos_x = pP->Old_x = 0;
    pP->Pos_y = pP->Old_y = 0;
    pP->Pos_z = pP->Old_z = 0;
    pP->pTmd = (ulong)pTmd;
    *(ulong *)&pP->Workm.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&pP->Workm.m[0][2] = 0;
    *(ulong *)&pP->Workm.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&pP->Workm.m[2][0] = 0;
    *(ulong *)&pP->Workm.m[2][2] = Swap_half32(0x1000);
    pP->Workm.t[0] = 0;
    pP->Workm.t[1] = 0;
    pP->Workm.t[2] = 0;
    *(ulong *)&pP->M[0][0] = Swap_half32(0x1000);
    *(ulong *)&pP->M[0][2] = 0;
    *(ulong *)&pP->M[1][1] = Swap_half32(0x1000);
    *(ulong *)&pP->M[2][0] = 0;
    *(ulong *)&pP->M[2][2] = Swap_half32(0x1000);
    pP->Attribute = 0;
    pP->Poly_rgb = RGB24(128, 128, 128);
    *(ulong *)&pP->Cdir_x = 0;
    pP->Cdir_z = 0;
    pP->Be_flg = 0;
    *(short *)&pP->Workm.t[0] = 0;
    pP->Parts_no = i;
    pP->Timer0 = 0;
    pP->Timer1 = 0;
    pP->Timer2 = 0;
    pP->Timer3 = 0;
    i++;
    pP++;
    pTmd += 0x18;
  } while (--n != 0);
  pP = pP0;
  pP0 = pEm->pSin_parts_ptr + 4;
  Old = pP0->pTmd;
  pP0->pTmd = pP->pTmd;
  Plw_hand_tmd = pP->pTmd;
  pP->pTmd = Old;
  ((void (*)(ENEMY_WORK *))Pl_weapon_init[(uchar)pEm->Type])(pEm);
  Snd_bank_load(1, (uchar)pEm->Type, (ulong *)(WORK_TOP + 0x1500), Snd_vb_buf);
}
