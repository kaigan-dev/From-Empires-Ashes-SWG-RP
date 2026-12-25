BorForce_Body = {
	name = "Force Body"	
}

function BorForce_Body:showHelp(pPlayer)
	local helpMessage = self.name .. ": "
	helpMessage =  helpMessage .. "As a major action, roll Inward vs DC 12 to cleanse your body of physical status effects such as toxins, bleeding, or stun. This may be performed even when stunned or otherwise unable to move. Once per day, recover Action pool equal to Force points spent."
	CreatureObject(pPlayer):sendSystemMessage(helpMessage)
end

function BorForce_Body:execute(pPlayer)

	local hasPower = CreatureObject(pPlayer):hasSkill("rp_frc_body")
	
	if(hasPower == false) then
		BorForceUtility:reportPowerNotKnown(pPlayer)
		return
	end
 

	local fpi = BorForceUtility:getForcePointInput(pPlayer)
	
	if(fpi < 1) then
		BorForceUtility:promptForcePointInput(pPlayer, self.name, "BorForce_Body", "onFPICallback")
	else 
		local oldfpi = fpi
		fpi = math.floor(BorForceUtility:capMaximumAllowedForcePoints(pPlayer, fpi))
		if oldfpi ~= fpi then
			CreatureObject(pPlayer):sendSystemMessage("Your max Force expenditure is currently " + fpi ". This will rise as you train.")
		end
		self:performAbility(pPlayer, fpi)
	end
end

function BorForce_Body:onFPICallback(pPlayer, pSui, eventIndex, remaining, spent) 
	local cancelPressed = (eventIndex == 1)

	if (cancelPressed) then
		return
	end
	
	spent = tonumber(spent)
	
	if(spent < 1) then
		CreatureObject(pPlayer):sendSystemMessage("You need to commit at least one force point to use this ability.")
		return
	end
	
	self:performAbility(pPlayer, spent)
end

function BorForce_Body:performAbility(pPlayer, fpi)
	local pGhost = CreatureObject(pPlayer):getPlayerObject()

	if (pGhost == nil) then
		return
	end
	
	local forcePower = math.floor(PlayerObject(pGhost):getForcePower())
	
	fpi = math.floor(fpi)
	
	local clientEffect = "clienteffect/pl_force_heal_self.cef"
	
	if(forcePower < fpi) then
		CreatureObject(pPlayer):sendSystemMessage("You don't have enough Force Power to commit " .. fpi .. " points.")
		return
	end
	
	--Begin Force Code
	local forceDieValue = math.random(1, 20)
	local skillValue = math.floor(CreatureObject(pPlayer):getSkillMod("rp_inward"))
	local forceTotal = math.floor(forceDieValue + skillValue)	
		
	local message = CreatureObject(pPlayer):getFirstName() .. " used " .. self.name .. ", rolling 1d20: " .. forceDieValue .. " + " .. skillValue .. " = " .. forceTotal .. " vs DC 12."

	if(forceTotal >= 12) then
		message = message .. " They rejuvinate themselves, healing physical ailments! "
		CreatureObject(pPlayer):playEffect(clientEffect, "")	
		local debugString = "DEBUG: APRecovery is set to " .. SceneObject(pPlayer):getStoredInt("APRecovery") .. " and RecoveryExhausted is set to " .. SceneObject(pPlayer):getStoredInt("APRecoveryExhausted")
		broadcastMessageWithName(pPlayer, debugString)

		--Disabling automatic recovery. Retain for re-use or reference if needed. Cagnaith 4/13/26
		if(SceneObject(pPlayer):getStoredInt("APRecovery") == 1 and SceneObject(pPlayer):getStoredInt("APRecoveryExhausted") == 0) then
			broadcastMessageWithName(pPlayer, "DEBUG: We have passed the IF statement and should be recovering AP.")
			CreatureObject(pPlayer):setHAM(3, math.min(CreatureObject(pPlayer):getHAM(3) + fpi, CreatureObject(pPlayer):getMaxHAM(3)))
			SceneObject(pPlayer):setStoredInt("APRecoveryExhausted", 1)
			SceneObject(pPlayer):setStoredInt("APRecovery", 0)
			message = message .. "They also recover ".. fpi .." action points!"
		end
	else 
		message = message .. " Unfortunately, their focus is broken, and they fail to rejuvinate themselves."
	end
	
	broadcastMessageWithName(pPlayer, message)
	

	--Drain Force Pool Accordingly.
	PlayerObject(pGhost):setForcePower(forcePower - fpi)	
end