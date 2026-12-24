/* Serpent Isle SI.EXE, overlay segment 321 (file offsets 0x08e7e0 to 0x08f868, 4232 bytes).
 * Borland C++ 2.0 -mm -O -P -Y rebuilds it byte for byte as C++.
 */

#include <stdio.h>
#include "objref.h"
#include "itemrec.h"
#include "colbuf.h"
#include "gumps.h"
#include "u7npc.h"
#include "npcref.h"
#include "u7manage.h"
#include "bltshape.h"
#include "u7event.h"
#include "itable.h"
#include "text.h"
#include "init.h"
#include "partymov.h"
#include "party.h"
#include "combat.h"
#include "crime.h"
#include "use.h"
#include "item.h"
#include "combmode.h"
#include "typelist.h"

#define PARTY_SIZE ((int)PartySize)

ProportionalTextPrinter CombatTextPrinter;

void CombatStatsGump::initialize()
{
	int height, width;

	stats = 0;
	switch (PartySize) {
	case 1:
		shape = 1481;
		break;
	case 2:
		shape = 1482;
		break;
	case 3:
		shape = 1483;
		break;
	case 4:
		shape = 1484;
		break;
	case 5:
		shape = 1485;
		break;
	case 6:
		shape = 1486;
		break;
	default:
		FatalError("Hey, we got more than 6 people in the party!");
	}
	gShapeManager.getShapeSize(&width, &height, shape);
	bounds.set(0, 0, width, height);
	add(&closeButton);
	closeButton.show();
	displayed = AvatarRef;
	displayed.off = 0;
	Control::show();
	CombatTextPrinter.setFont(2);
	char i;
	for (i = 0; i < PARTY_SIZE; i++) {
		add(&faces[i]);
		faces[i].setFrame(0);
		add(&attackModeButtons[i]);
		add(&protectButtons[i]);
	}
	update();
	moveTo(0, 0);
}

/* Each member's face, attack mode and protect button; the slots past the party are hidden. */
void CombatStatsGump::update()
{
	unsigned char i;
	int leader;
	objref npc;

	for (i = 0; i < PARTY_SIZE; i++) {
		if (i == 0) {
			if (Npc_hasPetraFlag(&AvatarRef))
				faces[0].setShape(1660);
			else {
				faces[0].setShape(Npc_isMale(&AvatarRef) ? 1651 : 1527);
				faces[0].setFrame(Npc_getSkinColor(&AvatarRef) * 2);
			}
		} else {
			switch (PartyMembers[i].type()) {
			case TYPE_DUPRE:
				faces[i].setShape(1647);
				break;
			case TYPE_SHAMINO:
				faces[i].setShape(1649);
				break;
			case TYPE_IOLO:
				faces[i].setShape(1648);
				break;
			case TYPE_F_AUTOMATON:
				if (Npc_hasPetraFlag(&AvatarRef)) {
					faces[i].setShape(Npc_isMale(&PartyMembers[i]) ? 1651 : 1527);
					faces[i].setFrame(Npc_getSkinColor(&AvatarRef) * 2);
				} else
					faces[i].setShape(1660);
				break;
			case TYPE_M_AUTOMATON:
				faces[i].setShape(1668);
				break;
			default:
				switch (Item_getNpcNumber(&PartyMembers[i])) {
				case 45:
					faces[i].setShape(1677);
					break;
				case 44:
					faces[i].setShape(1678);
					break;
				case 149:
					faces[i].setShape(1650);
					break;
				case 26:
					faces[i].setShape(1679);
					break;
				case 168:
					faces[i].setShape(1680);
					break;
				case 34:
					faces[i].setShape(1681);
					break;
				case 152:
					faces[i].setShape(1682);
					break;
				default:
					faces[i].setShape(1651);
					faces[i].setFrame(4);
					break;
				}
			}
		}
		faces[i].unlock();
		faces[i].show();
		faces[i].lock();
		attackModeButtons[i].setShape(1435);
		if (IsAvatarInCombat())
			attackModeButtons[i].setFrame(Item_getAttackMode(PartyMembers[i]));
		else
			attackModeButtons[i].setFrame(Item_getDefaultAttackMode(PartyMembers[i]));
		attackModeButtons[i].unlock();
		attackModeButtons[i].show();
		attackModeButtons[i].lock();
		protectButtons[i].setShape(1430);
		protectButtons[i].setFrame(0);
		protectButtons[i].unlock();
		protectButtons[i].show();
		protectButtons[i].lock();
	}
	leader = GetGroupLeader(ALIGNMENT_GOOD);
	if (leader != -1) {
		GetNpcIbo(&npc, leader);
		int index = GetPartyIndex(npc);
		if (index < PARTY_SIZE)
			protectButtons[index].setFrame(1);
	}
	for (i = PARTY_SIZE; i < 6; i++) {
		faces[i].unlock();
		faces[i].hide();
		faces[i].lock();
		attackModeButtons[i].unlock();
		attackModeButtons[i].hide();
		attackModeButtons[i].lock();
		protectButtons[i].unlock();
		protectButtons[i].hide();
		protectButtons[i].lock();
	}
}

unsigned char CombatStatsGump::handle(MouseState *event)
{
	unsigned char result = 0;

	if (!isVisible())
		return 0;
	int x = MouseState_getX(event);
	int y = event->y;
	if (!bounds.contains(x, y))
		return 0;
	int hit = gShapeManager.isCursorInBounds(shape, 0, bounds, Point(x, y));
	if (!hit)
		return 0;
	if ((result = closeButton.handle(event)) != 0) {
		switch (result) {
		case BUTTON_CLICKED:
			return GUMP_CLOSE;
		default:
			return result;
		}
	}
	char i;
	for (i = 0; i < PARTY_SIZE; i++) {
		if (attackModeButtons[i].isVisible()) {
			if ((result = attackModeButtons[i].handle(event)) != 0) {
				int mode;
				if (result == GUMP_HANDLED)
					return result;
				mode = attackModeButtons[i].getFrame();
				if (mode == ATTACK_PROTECT && protectButtons[i].getFrame()) {
					mode++;
					attackModeButtons[i].setFrame(mode);
				}
				if (i != 0) {
					if (mode == ATTACK_MANUAL)
						attackModeButtons[i].setFrame(ATTACK_NEAREST);
				} else {
					switch (mode) {
					case ATTACK_BERSERK:
					case ATTACK_PROTECT:
						attackModeButtons[i].setFrame(ATTACK_DEFEND);
						break;
					case ATTACK_FLANK:
					case ATTACK_FLEE:
					case ATTACK_RANDOM:
						attackModeButtons[i].setFrame(ATTACK_MANUAL);
						break;
					}
				}
				objref member = PartyMembers[i];
				if (attackModeButtons[i].getFrame() != Item_getDefaultAttackMode(member)) {
					Item_setDefaultAttackMode(member, attackModeButtons[i].getFrame());
					if (IsAvatarInCombat()) {
						Item_setAttackMode(member, attackModeButtons[i].getFrame());
						goto handled;
					}
				}
				return GUMP_HANDLED;
			}
		}
		if (protectButtons[i].isVisible()) {
			if ((result = protectButtons[i].handle(event)) != 0) {
				switch (result) {
				case BUTTON_ON:
					if (attackModeButtons[i].getFrame() != ATTACK_PROTECT) {
						objref member = PartyMembers[i];
						if (PARTY_SIZE > 1) {
							int leader = GetGroupLeader(ALIGNMENT_GOOD);
							if (leader != -1) {
								objref npc;
								GetNpcIbo(&npc, leader);
								int index = GetPartyIndex(npc);
								if (index < PARTY_SIZE)
									protectButtons[index].setFrame(0);
							}
							leader = Item_getNpcNumber(&member);
							SetGroupLeader(leader);
						}
						break;
					}
					protectButtons[i].setFrame(0);
					break;
				case BUTTON_OFF:
					ClearGroupLeader(ALIGNMENT_GOOD);
					ReleaseProtectors(ALIGNMENT_GOOD, -1);
					break;
				}
			handled:
				return GUMP_HANDLED;
			}
		}
		if (faces[i].isVisible() && (result = faces[i].handle(event)) != 0) {
			switch (result) {
			case BUTTON_CLICKED:
				return GUMP_SELECT_ITEM;
			case BUTTON_DOUBLE_CLICK:
				owner = objref(PartyMembers[i].off);
				return GUMP_OWNER;
			default:
				return result;
			}
		}
	}
	if (event->action == MOUSE_CLICK)
		return GUMP_MOVE;
	if (event->action == MOUSE_RELEASE)
		return GUMP_NO_DROP;
	return 0;
}

void CombatStatsGump::draw(View *target)
{
	if (isVisible()) {
		int x = bounds.x;
		int y = bounds.y;
		ShapeManager_draw(&gShapeManager, target, x, y, shape, 0, 0, 0);
		View *saved = CombatTextPrinter.target;
		CombatTextPrinter.target = target;
		char i;
		char text[20];
		int textX = 97;
		int textY = 99;
		sprintf(text, GetGameText(3, 239), (unsigned char)(GetNpcBufferForIbo(&AvatarRef)->magic & 0x1f));
		CombatTextPrinter.x = x + textX;
		CombatTextPrinter.y = y + textY;
		CombatTextPrinter.printString(text);
		textY = 112;
		sprintf(text, GetGameText(3, 239), (unsigned char)(GetNpcBufferForIbo(&AvatarRef)->mana & 0x1f));
		CombatTextPrinter.x = x + textX;
		CombatTextPrinter.y = y + textY;
		CombatTextPrinter.printString(text);
		textX = 68;
		for (i = 0; i < PARTY_SIZE; i++) {
			textX += 29;
			textY = 35;
			sprintf(text, GetGameText(3, 239), (unsigned char)(GetNpcBufferForIbo(&PartyMembers[i])->combat & 0x1f));
			CombatTextPrinter.x = x + textX;
			CombatTextPrinter.y = y + textY;
			CombatTextPrinter.printString(text);
			textY = 48;
			sprintf(text, GetGameText(3, 239), Item_getHitPoints(&PartyMembers[i]));
			CombatTextPrinter.x = x + textX;
			CombatTextPrinter.y = y + textY;
			CombatTextPrinter.printString(text);
		}
		CombatTextPrinter.target = saved;
	}
}

void CombatStatsGump::moveTo(int x, int y)
{
	char i;

	bounds.moveTo(x, y);
	closeButton.moveTo(x + 23, y + 86);
	for (i = 0; i < 6; i++) {
		int dy = 15;
		if (i == 0 && !Npc_isMale(&AvatarRef))
			dy -= 2;
		faces[i].moveTo(x + i * 29 + 97, y + dy);
		attackModeButtons[i].moveTo(x + i * 29 + 111, y + 73);
		protectButtons[i].moveTo(x + i * 29 + 110, y + 87);
	}
}

unsigned char CombatStatsGump::accepts(objref, int, int) { return 0; }

objref CombatStatsGump::selected()
{
	objref result = 0;

	return result;
}

int CombatStatsGump::mouseX() { return clickX; }

int CombatStatsGump::mouseY() { return clickY; }

int CombatStatsGump::dragX() { return dragOffsetX; }

int CombatStatsGump::dragY() { return dragOffsetY; }

void CombatStatsGump::setDragX(int x) { dragOffsetX = x; }

void CombatStatsGump::setDragY(int y) { dragOffsetY = y; }

void CombatStatsGump::refresh(char force)
{
	if (dirty || force)
		update();
}

unsigned char CombatStatsGump::findPosition(objref, int *, int *) { return 0; }
