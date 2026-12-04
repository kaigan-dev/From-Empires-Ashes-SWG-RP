/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef D20COMMAND_H_
#define D20COMMAND_H_


#include "server/zone/borrie/BorrieRPG.h"
#include "server/zone/borrie/BorDice.h"
#include "server/zone/borrie/BorSkill.h"

#include "server/zone/objects/creature/sui/D20CommandSuiCallback.h"

class D20Command : public QueueCommand {

public:
	D20Command(const String& name, ZoneProcessServer* server) : QueueCommand(name, server) {

	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		if (!creature->isPlayerCreature())
			return GENERALERROR;

		ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();

		if (ghost == nullptr)
			return GENERALERROR;

		int adminLevelCheck = ghost->getAdminLevel();

		StringTokenizer args(arguments.toString());

		try {

			ManagedReference<SceneObject*> object;			  // The Target Object
			ManagedReference<CreatureObject*> targetCreature; // The Target Object as a Creature
			ManagedReference<AiAgent*> pet;
			bool rollOtherFlag = false;

			if(adminLevelCheck) {
				if(creature->getStoredInt("block_target_rolling") != 1) {
					if (target != 0) {
						object = server->getZoneServer()->getObject(target, false);
						//if (object->isCreatureObject())
								if (object == nullptr) {
									targetCreature = creature;
								}
						if (object->isCreatureObject()) {
							targetCreature = object->asCreatureObject();
							rollOtherFlag = true;
						}
						else
							targetCreature = creature;
					} else
						targetCreature = creature;
				} else 
					targetCreature = creature;
			} else if(creature->getStoredInt("block_target_rolling") != 1) {
				//creature->sendSystemMessage("DEBUG: You are not an admin.");
				if (target != 0) {
					//creature->sendSystemMessage("DEBUG: You have a target.");
					object = server->getZoneServer()->getObject(target, false);
					//if (object->isCreatureObject())
					if (object == nullptr) {
						//creature->sendSystemMessage("DEBUG: Your target is null though.");
						targetCreature = creature;
					}
					if (object->isCreatureObject()) {
						//creature->sendSystemMessage("DEBUG: Your target is a creature.");
						for (int i = 0; i < ghost->getActivePetsSize(); ++i) {
							pet = ghost->getActivePet(i);
							if(creature == object->asCreatureObject()->getLinkedCreature().get()) {
								targetCreature = object->asCreatureObject();
								//creature->sendSystemMessage("DEBUG: You own the target creature. Setting it as the target for rolling.");
								rollOtherFlag = true;
							} else {
								targetCreature = creature;
							}
						}
					} else {
						targetCreature = creature;
					}
				}
			}

			if(rollOtherFlag == false) {
				targetCreature = creature;
			}
			

			String command, Result, secondCommand, thirdCommand;
			if (args.hasMoreTokens()) {
				args.getStringToken(command);
				//creature->sendSystemMessage("Debug: First command is " + command + ".");
				command = command.toLowerCase();
				if (args.hasMoreTokens()) {
					args.getStringToken(secondCommand);
					secondCommand = secondCommand.toLowerCase();
					//creature->sendSystemMessage("Debug: Second command is " + secondCommand + ".");
				}
				if (args.hasMoreTokens()) {
					args.getStringToken(thirdCommand);
					thirdCommand = thirdCommand.toLowerCase();
					//creature->sendSystemMessage("Debug: Third command is " + thirdCommand + ".");
				}


				if (command == "help") {
					HelpDisplay(creature);
					return SUCCESS;
				} else if ((BorSkill::GetStringIsSkill(command) || BorSkill::GetStringIsAttribute(command)) && (secondCommand == "" || secondCommand == "secret" || secondCommand == "Secret" || secondCommand == "SECRET")) {     //Roll without Advantage or Disadvantage
					if(adminLevelCheck > 0 || rollOtherFlag) {
						if(secondCommand == "secret") {
							BorrieRPG::BroadcastAmongAdmins(targetCreature, BorDice::RollSkill(targetCreature, command, secondCommand));
						}
						else {
							BorrieRPG::BroadcastRoll(targetCreature, BorDice::RollSkill(targetCreature, command, secondCommand));
						}
					} else {
						//Original. Allowed players to roll for NPCs.
						//BorrieRPG::BroadcastRoll(creature, targetCreature, BorDice::RollSkill(targetCreature, command));
						if(secondCommand == "secret") {
							String outputMsg = BorDice::RollSkill(creature, command, secondCommand);
							BorrieRPG::BroadcastAmongAdmins(creature, outputMsg);
							creature->sendSystemMessage(outputMsg);
						}
						else {
							BorrieRPG::BroadcastMessage(creature, BorDice::RollSkill(creature, command, secondCommand));
						}
					}
				} else if ((BorSkill::GetStringIsSkill(command) || BorSkill::GetStringIsAttribute(command)) && (secondCommand != "" && secondCommand != "secret" && secondCommand != "Secret" && secondCommand != "SECRET")) {     //Roll with Advantage or Disadvantage
					if(adminLevelCheck > 0) {
						if(thirdCommand == "secret") {
							BorrieRPG::BroadcastAmongAdmins(targetCreature, BorDice::RollSkill(targetCreature, command, secondCommand));
						}
						else {
							BorrieRPG::BroadcastRoll(targetCreature, BorDice::RollSkill(targetCreature, command, secondCommand));
						}
					} else {
						if(thirdCommand == "secret") {
						String outputMsg = BorDice::RollSkill(creature, command, secondCommand);
						BorrieRPG::BroadcastAmongAdmins(creature, outputMsg);
						creature->sendSystemMessage(outputMsg);
						}
						else {
						BorrieRPG::BroadcastRoll(creature, BorDice::RollSkill(creature, command, secondCommand));
						}
					}
				} else if (BorDice::GetCommandIsDie(command)) {
					if (secondCommand != "") {
						//args.getStringToken(secondCommand);
						Result = BorDice::RollRPDie(targetCreature, command, Integer::valueOf(secondCommand));
					} else
						Result = BorDice::RollRPDie(targetCreature, command);
					if (Result == "fail") {
						creature->sendSystemMessage("ERROR: Attempted to roll die for " + command + " and failed.");
					} else
						if(adminLevelCheck > 0) {
							creature->sendSystemMessage("DEBUG: Line 168");
							BorrieRPG::BroadcastRoll(creature, targetCreature, Result);
						} else {
							creature->sendSystemMessage("DEBUG: Line 171");
							BorrieRPG::BroadcastRoll(targetCreature, Result);
							
						}				
				} else {
					throw Exception();
				}
			} else {
				//Open SUI Menu
				ManagedReference<SuiListBox*> box = new SuiListBox(creature, SuiWindowType::JUKEBOX_SELECTION);
				box->setCallback(new D20CommandSuiCallback(creature->getZoneServer(), target, 1, adminLevelCheck));
				if (adminLevelCheck > 0)
					box->setPromptTitle("D20 Dicebag Menu, Target: " + targetCreature->getDisplayedName());
				else {
					box->setPromptTitle("D20 Dicebag Menu");
				}
				box->setPromptText("What would you like to do? Rolling a die will allow you to choose the die type and how many die to roll.\nYou can use this command by typing (/d20 <count>d<die> <modifier>), i.e. /d20 1d20 5, /d20 2d6, or /d20 4d10 -2");
				box->setCancelButton(true, "@cancel");
				box->addMenuItem("Roll a Die");
				box->addMenuItem("Roll Attribute");
				box->addMenuItem("Roll Skill");
				creature->getPlayerObject()->addSuiBox(box);
				creature->sendMessage(box->generateMessage());
			}
		} catch (Exception& e) {
			creature->sendSystemMessage("Invalid arguments for D20 command. Help: /d20 help");
		}

		creature->sendSystemMessage("DEBUG: Unexpectedly reached the end?");
		return SUCCESS;
	}

	void HelpDisplay(CreatureObject* creature) const {
		ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();
		StringBuffer text;
		text << "-D20 COMMAND-------------------" << endl;

		ManagedReference<SuiMessageBox*> box = new SuiMessageBox(creature, SuiWindowType::NONE);
		box->setPromptTitle("D20 COMMAND HELP");
		box->setPromptText(text.toString());
		ghost->addSuiBox(box);
		creature->sendMessage(box->generateMessage());
	}

};

#endif 
