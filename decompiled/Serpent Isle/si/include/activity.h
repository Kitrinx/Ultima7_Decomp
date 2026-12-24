#ifndef ACTIVITY_H
#define ACTIVITY_H

/* NPC activity codes, as the game lists them: work types 0-31, then helper activities. */
#define WORK_COMBAT             0
#define WORK_HOR_PACE           1
#define WORK_VER_PACE           2
#define WORK_TALK               3
#define WORK_DANCE              4
#define WORK_EAT                5
#define WORK_FARM               6
#define WORK_TEND_SHOP          7
#define WORK_MINER              8
#define WORK_HOUND              9
#define WORK_STAND              10
#define WORK_LOITER             11
#define WORK_WANDER             12
#define WORK_BLACKSMITH         13
#define WORK_SLEEP              14
#define WORK_WAIT               15
#define WORK_MAJOR_SIT          16
#define WORK_GRAZE              17
#define WORK_BAKE               18
#define WORK_SEW                19
#define WORK_SHY                20
#define WORK_LAB                21
#define WORK_THIEF              22
#define WORK_WAITER             23
#define WORK_SPECIAL            24      /* walking somewhere for usecode */
#define WORK_KID_GAMES          25
#define WORK_EAT_AT_INN         26
#define WORK_DUEL               27
#define WORK_PREACH             28
#define WORK_PATROL             29
#define WORK_DESK_WORK          30
#define WORK_FOLLOW_AVT         31
#define WORK_GOTO_ITEM          32
#define WORK_GRAB_ITEM          33
#define WORK_DROP_ITEM          34
#define WORK_SIT                35
#define WORK_FILL_BUCKET        36
#define WORK_READ               37
#define WORK_PAY_RESPECTS       38
#define WORK_FILL_WATER_TROUGH  39
#define WORK_ARCHERY            40
#define WORK_FENCING            41
#define WORK_READY_HAND         42
#define WORK_PAUSE              43
#define WORK_MOVE_ITEM          44
#define WORK_CHECK_LIGHT        45
#define WORK_TAG                46
#define WORK_HACK_SIT           47
#define WORK_ARREST             48
#define WORK_GOTO_SCH_D         49
#define WORK_GOTO_REM_L         50
#define WORK_CHECK_SHUTTERS     51
#define WORK_CHECK_AREA         52
#define WORK_NONE               255     /* no activity at this hour */

#endif
