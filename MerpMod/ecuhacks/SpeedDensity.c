/*
	Copyright (C) 2012-2013 Merrill A. Myers III merrillamyersiii@gmail.com
	
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.
*/

#include "EcuHacks.h"

#if SD_HACKS

float ComputeMassAirFlow(TwoDTable* MafScalingTable, float MafVoltage)
{

#if CAN_HACKS
	CustomCanService();
#endif	
	
	pRamVariables.MafFromSensor = Pull2DHooked(MafScalingTable,MafVoltage);	

#if DUALMAF_HACKS	
	pRamVariables.MafFromDualSensorScaling = BlendCurve(Pull2DHooked(&MafScalingTable1,MafVoltage),Pull2DHooked(&MafScalingTable2,MafVoltage),MassAirFlowScalingBlendCurveSwitch);
#endif

#if SWITCH_HACKS
	pRamVariables.VolumetricEfficiency = BlendAndSwitchCurve(VETableGroup, *pManifoldAbsolutePressure, *pEngineSpeed, SpeedDensityBlendCurveSwitch);
#else
	pRamVariables.VolumetricEfficiency = Pull3DHooked(&VolumetricEfficiencyTable1, *pManifoldAbsolutePressure, *pEngineSpeed);
#endif
		
	pRamVariables.AtmosphericCompensation = Pull3DHooked(&AtmosphericCompensationTable, *pManifoldAbsolutePressure, *pAtmoPress);
#if SD_DMAP
	pRamVariables.DeltaMapCompensation = Pull3DHooked(&SDDeltaMapTable, *pDeltaMap, *pEngineSpeed);
#endif

    // ===================================================================================
    //                  SPEED DENSITY AIRFLOW CALCULATION LOGIC
    // ===================================================================================

// Targets without both temperature addresses always use the original calculation.
#if defined(pIntakeChargeTemp) && defined(pEngineCoolantTemperature)
	if (SdCompEnable == 1)
    {
		// --- Multiplicative Only "REFERENCE & CORRECT" ---
        // This method calculates a "Reference Airflow" and uses the compensation tables
        // to provide the full temperature correction.
        // It should be used with the tiny SpeedDensityConstantRef (~0.00001277).
		pRamVariables.SdIatComp = Pull3DHooked(&SdIatCompTable, *pIntakeChargeTemp, *pManifoldAbsolutePressure);
		pRamVariables.SdEctComp = Pull3DHooked(&SdEctCompTable, *pEngineCoolantTemperature, *pManifoldAbsolutePressure);
        // Step 1: Calculate Reference Airflow. Notice NO division by temperature here.
		pRamVariables.MafFromSpeedDensity = 
			Displacement * 
			(*pEngineSpeed) * 
			(*pManifoldAbsolutePressure) * 
			pRamVariables.VolumetricEfficiency * 
			pRamVariables.AtmosphericCompensation *
#if SD_DMAP
			pRamVariables.DeltaMapCompensation *
#endif
			SpeedDensityConstantRef * // Use the tiny SD reference constant 37563D1Bh 0.00001277

        // Step 2: Apply compensations. The IAT table provides the SOLE temperature correction.
        
        pRamVariables.SdIatComp *
        pRamVariables.SdEctComp;
    } 
	else
#endif
	{
		// --- ORIGINAL "DIRECT PHYSICS" ---
        // This method calculates the final airflow in one step using the Ideal Gas Law.
        // It should be used with the larger SpeedDensityConstant_Physics (~0.00387).
        // The IAT/ECT compensation tables MUST NOT be used.

		float intakeAirTempInKelvin = (*pIntakeAirTemp) + CelsiusToKelvin;
		
		pRamVariables.MafFromSpeedDensity = 
			(Displacement * 
			(*pEngineSpeed) * 
			(*pManifoldAbsolutePressure) * 
			pRamVariables.VolumetricEfficiency * 
			pRamVariables.AtmosphericCompensation *
#if SD_DMAP
			pRamVariables.DeltaMapCompensation *
#endif
			SpeedDensityConstant) / intakeAirTempInKelvin; // Use the larger physics constant and divide by temp
	}

    // ===================================================================================
    //                  FINAL AIRFLOW MODE SELECTION
    // ===================================================================================

	if (pRamVariables.MafMode == MafModeSpeedDensity)
	{
		return pRamVariables.MafFromSpeedDensity;
	}
	else if (pRamVariables.MafMode == MafModeSDBlending)
	{
		pRamVariables.SDMafBlendRatio = Pull3DHooked(&SDBlendingTable, *pManifoldAbsolutePressure, *pEngineSpeed);
		
		pRamVariables.SDMafFromBlend = 
		((pRamVariables.MafFromSpeedDensity * pRamVariables.SDMafBlendRatio) +
		(pRamVariables.MafFromSensor * 
		(1 - pRamVariables.SDMafBlendRatio)));
		
		return pRamVariables.SDMafFromBlend;
	}
#if DUALMAF_HACKS	
	else if (pRamVariables.MafMode == MafModeDualSDBlending)
	{
		pRamVariables.SDMafBlendRatio = Pull3DHooked(&SDBlendingTable, *pManifoldAbsolutePressure, *pEngineSpeed);
		
		pRamVariables.SDMafFromBlend = 
		((pRamVariables.MafFromSpeedDensity * pRamVariables.SDMafBlendRatio) +
		(pRamVariables.MafFromDualSensorScaling * 
		(1 - pRamVariables.SDMafBlendRatio)));
		
		return pRamVariables.SDMafFromBlend;		
	}
	else if (pRamVariables.MafMode == MafModeSensorDualScaling)
	{
		return pRamVariables.MafFromDualSensorScaling;	
	}
#endif
	
	else
	{
		return pRamVariables.MafFromSensor;
	}
}
#endif