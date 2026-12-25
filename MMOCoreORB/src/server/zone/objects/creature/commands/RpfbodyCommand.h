/*
				Copyright <SWGEmu>
			Command written by Borrie BoBaka
		See file COPYING for copying conditions.*/

#ifndef RPFBODYCOMMAND_H_
#define RPFBODYCOMMAND_H_

#include "server/zone/borrie/BorUtil.h"
//#include <variant>

class RpfbodyCommand : public QueueCommand {

public: 
	RpfbodyCommand(const String& name, ZoneProcessServer* server) : QueueCommand(name, server) {
	
	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {
		String forcePowerName = "Body";
		StringTokenizer args(arguments.toString());
		int forcePointInput = -1;
		String forcePointInputString;
		String APRecovery;
		creature->setStoredInt("APRecovery", 0);
		if (args.hasMoreTokens()) {
			args.getStringToken(forcePointInputString);

			/*
			String incomingString;
			args.getStringToken(incomingString);
			//String* sRef = incomingString;
			//bool isInt = std::holds_alternative<std::int>(sRef);
			bool isInt = std::isdigit(incomingString);

			if(isInt == true) {
				forcePointInputString = incomingString;
				if (args.hasMoreTokens()) {
					args.getStringToken(APRecovery);
				}
			} else {
				APRecovery = incomingString;
			}
				*/
		}

		if(forcePointInputString == "help" || APRecovery == "help" ) {
			BorUtil::CallScreenplayFunction(creature, "BorForce_" + forcePowerName, "showHelp");
			return SUCCESS;
		}

		if(forcePointInputString == "recover") {
			creature->setStoredInt("APRecovery", 1);
		} else {
			forcePointInput = Integer::valueOf(forcePointInputString);
			creature->setStoredInt("force_command_fpi", forcePointInput);
		}

		if (args.hasMoreTokens()) {
			args.getStringToken(APRecovery);
			if(APRecovery == "recover") {
				creature->setStoredInt("APRecovery", 1);
			} else
				creature->setStoredInt("APRecovery", 0);
		}
		
		BorUtil::CallScreenplayFunction(creature, "BorForce_" + forcePowerName, "execute");
	
		return SUCCESS;
	}

};

#endif //RPFBODYCOMMAND_H_