#ifndef RESTRPCOMMANDSUICALLBACK_H_
#define RESTRPCOMMANDSUICALLBACK_H_

#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/creature/ai/Creature.h"
#include "server/zone/objects/creature/ai/DroidObject.h"

class RestRPCommandSuiCallback : public SuiCallback {
private:
	//int state;
	uint64 target;
	//int adminLevel;

public:
	RestRPCommandSuiCallback(ZoneServer* server, uint64 _target) : SuiCallback(server) {
		//state = _state;
		target = _target;
		//adminLevel = _adminLevel;
	}

	void run(CreatureObject* player, SuiBox* suiBox, uint32 eventIndex, Vector<UnicodeString>* args) {
		bool cancelPressed = (eventIndex == 1);
		int index = Integer::valueOf(args->get(0).toString());

		ManagedReference<PlayerObject*> ghost = player->getPlayerObject();

		if (ghost == nullptr)
			return;

		int adminLevelCheck = ghost->getAdminLevel();

		//Assigning who the target will be when it comes to rolling these bones.
		ManagedReference<CreatureObject*> targetCreature;
		if (adminLevelCheck > 0) {
			ManagedReference<SceneObject*> object;
			if (target != 0) {
				object = player->getZoneServer()->getObject(target, false);
			}

			if (object != nullptr) {
				if (object->isCreatureObject()) {
					targetCreature = object->asCreatureObject();
				} else {
					targetCreature = player;
				}
			} else {
				targetCreature = player;
			}

		} else {
			targetCreature = player;
		}

		if (cancelPressed)
			return;

		if(index == 0) {
			BorCharacter::PerformShortRest(targetCreature);
		}
		else if(index == 1) {
			ManagedReference<PlayerObject*> ghost = targetCreature->getPlayerObject();
			int adminLevelCheck = ghost->getAdminLevel();
			uint64 time = Time::currentNanoTime() / 1000000;
			if(time < targetCreature->getStoredLong("last_rest") && adminLevelCheck == 0) {
				uint64 timeRemaining = targetCreature->getStoredLong("last_rest") - time;
				targetCreature->sendSystemMessage("You can rest again in " + String::valueOf(timeRemaining / 3600000) + " hours.");
				return;
				}

			String zone = targetCreature->getZone()->getZoneName();

			bool isBuildingAdmin = false;
			bool isBuildingAllowed = false;
			ManagedReference<SceneObject*> rootParent = targetCreature->getRootParent();
			if(rootParent != nullptr && rootParent->isBuildingObject()) {
	        	BuildingObject* building = cast<BuildingObject*>( rootParent.get());
				isBuildingAdmin = building->isOnAdminList(targetCreature);
				isBuildingAllowed = building->isOnEntryList(targetCreature);
				}

			bool isInCity = false;
			ManagedReference<CityRegion*> cr = targetCreature->asSceneObject()->getCityRegion().get();
			if(cr != nullptr) {
				isInCity = true;
			}

			bool isInCamp = false;
			ManagedReference<CampSiteActiveArea*> campArea = targetCreature->getCurrentCamp();
			if(campArea != nullptr) {
				isInCamp = true;
			}
			
			if(zone == "tutorial" || zone == "rp_ship_a" || isBuildingAdmin || isBuildingAllowed || isInCity || isInCamp || adminLevelCheck > 0) {
				BorCharacter::FillAllPools(targetCreature);
				//BorCharacter::HandleDarksideFading(targetCreature);
				targetCreature->setStoredInt("hero_point_used", 0);
				targetCreature->setStoredInt("APRecoveryExhausted", 0);
				targetCreature->setStoredLong("last_rest", time + 20 * 60 * 60 * 1000); 

				/* Pets previously rested for free but now must use their own paid option below.
				for (int i = 0; i < ghost->getActivePetsSize(); ++i) {
					ManagedReference<AiAgent*> pet = ghost->getActivePet(i);
					if(!pet->asCreatureObject()->isDead())
						BorCharacter::FillAllPools(pet->asCreatureObject());
				}
				*/
			}
			else {
				targetCreature->sendSystemMessage("You can only perform a long rest in a city, camp, or a building that you have been granted access to.");
			}
		}
		else if(index == 2 && targetCreature->hasSkill("rp_frc_meditate")) {
			BorCharacter::PerformMeditateRest(targetCreature);
		}
		else if((index == 2 || index == 3) && ghost->getActivePetsSize() > 0) {
					String zone = targetCreature->getZone()->getZoneName();

					bool isBuildingAdmin = false;
					bool isBuildingAllowed = false;
					ManagedReference<SceneObject*> rootParent = targetCreature->getRootParent();
					if(rootParent != nullptr && rootParent->isBuildingObject()) {
	            		BuildingObject* building = cast<BuildingObject*>( rootParent.get());
						isBuildingAdmin = building->isOnAdminList(targetCreature);
						isBuildingAllowed = building->isOnEntryList(targetCreature);
					}

					bool isInCity = false;
					ManagedReference<CityRegion*> cr = targetCreature->asSceneObject()->getCityRegion().get();
					if(cr != nullptr) {
						isInCity = true;
					}
					
					bool isInCamp = false;
					ManagedReference<CampSiteActiveArea*> campArea = targetCreature->getCurrentCamp();
					if(campArea != nullptr) {
						isInCamp = true;
					}

					if(zone == "tutorial" || zone == "rp_ship_a" || isBuildingAdmin || isBuildingAllowed || isInCity || isInCamp || adminLevelCheck > 0) {

						for (int i = 0; i < ghost->getActivePetsSize(); ++i) {
							ManagedReference<AiAgent*> pet = ghost->getActivePet(i);
							//if(!pet->asCreatureObject()->isDead())
							//int costPerPoint = pet->getStoredInt("healCost");
							int costPerPoint = 10;
							String petRarity = pet->getStoredString("petRarity");
							int pointsToHeal = 0;
							int curHealth = pet->getHAM(0);
							int curAction = pet->getHAM(3);
							int curWill = pet->getHAM(6);
							int maxHealth = pet->getMaxHAM(0);
							int maxAction = pet->getMaxHAM(3);
							int maxWill = pet->getMaxHAM(6);
							pointsToHeal = (maxHealth - curHealth) + (maxAction - curAction) + (maxWill - curWill);

							if(petRarity == "Common")
								costPerPoint = 10;
							else if(petRarity == "Uncommon")
								costPerPoint = 20;
							else if(petRarity == "Rare")
								costPerPoint = 30;
							else if(petRarity == "Epic")
								costPerPoint = 50;
							else if(petRarity == "Legendary")
								costPerPoint = 70;
							else {
								targetCreature->sendSystemMessage("Your pet's rarity of " + petRarity + " is not valid. Contact a GM or admin to correct the deed and spawn a new one.");
								return;
							}

							int totalCost = pointsToHeal * costPerPoint;

							if(targetCreature->getCashCredits() - totalCost >= 0) {
								targetCreature->subtractCashCredits(totalCost);
								BorrieRPG::BroadcastMessage(targetCreature, targetCreature->getFirstName() + " took time to repair and/or care for their pet.");
								targetCreature->sendSystemMessage("You have been charged " + String::valueOf(totalCost) + " credits to heal your pet.");
								BorCharacter::FillAllPools(pet->asCreatureObject());
							}
							else {
								targetCreature->sendSystemMessage("You do not have enough credits to afford to heal your pet.");
							}
						}
					}
					else {
						targetCreature->sendSystemMessage("You can only rest your pet in a city, camp, or a building that you have been granted access to.");
					}	
				}

		//targetCreature->setStoredInt("power_attack_count", 0);
	}
};

#endif