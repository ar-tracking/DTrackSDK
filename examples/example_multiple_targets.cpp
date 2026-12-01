/* DTrackSDK in C++: example_multiple_targets.cpp
 *
 * C++ example using multiple targets of standard bodies.
 *
 * Copyright (c) 2026 Advanced Realtime Tracking GmbH & Co. KG
 * 
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of copyright holder nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 * 
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 * 
 * Purpose:
 *  - example with or without DTrack2/DTRACK3/DTRACK4 remote commands
 *  - in communicating mode: starts measurement, collects some frames and stops measurement again
 *  - in listening mode: please start measurement manually e.g. in DTrack frontend application
 *  - for DTrackSDK v2.11.0 (or newer)
 */

#include "DTrackSDK.hpp"

#include <iostream>
#include <iomanip>

// global DTrackSDK
static DTrackSDK* dt = NULL;

// prototypes
static void output_to_console();
static bool data_error_to_console();
static void messages_to_console();


/**
 * \brief Main.
 */
int main( int argc, char** argv )
{
	if ( argc != 2 )
	{
		std::cout << "Usage: example_multiple_targets [<server host/ip>:]<data port>[:fw]" << std::endl;
		return -1;
	}

	// initialization:

	dt = new DTrackSDK( (const char *)argv[ 1 ] );

	if ( ! dt->isValid() )
	{
		if ( ! dt->isDataInterfaceValid() )
		{
			std::cout << "DTrackSDK fatal error: initializing data interface" << std::endl;
		}
		else if ( ! dt->isCommandInterfaceValid() )
		{
			std::cout << "DTrackSDK error: cannot connect to ATC" << std::endl;
		}
		else if ( ! dt->isCommandInterfaceFullAccess() )  // ensure full access for DTRACK commands, if in communicating mode
		{
			std::cout << "DTrackSDK error: full access to ATC required" << std::endl;
		}                                                 // maybe DTRACK frontend is still connected to ATC

		delete dt;
		return -3;
	}

	std::cout << "Connected to ATC '" << argv[ 1 ] << "', listening at local data port " << dt->getDataPort() << std::endl;

//	dt->setCommandTimeoutUS( 30000000 );  // NOTE: change here timeout for exchanging commands, if necessary
//	dt->setDataTimeoutUS( 3000000 );      // NOTE: change here timeout for receiving tracking data, if necessary
//	dt->setDataBufferSize( 100000 );      // NOTE: change here buffer size for receiving tracking data, if necessary

	// measurement:

	if ( dt->isCommandInterfaceValid() )
	{
		if ( ! dt->startMeasurement() )  // start measurement
		{
			std::cout << "Measurement start failed!" << std::endl;
			data_error_to_console();
			messages_to_console();
			delete dt;
			return -4;
		}
	}

	int count = 0;
	while ( count++ < 1000 )  // collect 1000 frames
	{
		if ( dt->receive() )
		{
			output_to_console();
		}
		else
		{
			data_error_to_console();
			if ( dt->isCommandInterfaceValid() )  messages_to_console();
		}

		if ( ( count % 100 == 1 ) && dt->isCommandInterfaceValid() )
			messages_to_console();
	}

	if ( dt->isCommandInterfaceValid() )
	{
		dt->stopMeasurement();  // stop measurement
		messages_to_console();
	}

	delete dt;  // clean up
	return 0;
}


/**
 * \brief Prints current tracking data to console.
 */
static void output_to_console()
{
	std::cout.precision( 3 );
	std::cout.setf( std::ios::fixed, std::ios::floatfield );

	std::cout << std::endl << "frame " << dt->getFrameCounter() << " ts " << dt->getTimeStamp()
	          << " ets " << dt->getTimeStampSec() << "." << std::setfill( '0' ) << std::setw( 6 ) << dt->getTimeStampUsec()
	          << " lat " << dt->getLatencyUsec()
	          << std::endl;

	std::cout << "      nbod " << dt->getNumBody() << " status " << ( dt->isStatusAvailable() ? "yes" : "no" )
	          << std::endl;

	// Standard bodies with multiple targets:
	for ( int i = 0; i < dt->getNumBody(); i++ )
	{
		int numMultiple = dt->getNumBodyMultiple( i );

		if ( numMultiple == 0 )
		{
			std::cout << "bod id " << i << " not tracked" << std::endl;
		}
		else
		{
			for ( int ind = 0; ind < numMultiple; ++ind )
			{
				const DTrackBodyMultiple* body = dt->getBodyMultiple( i, ind );
				if ( body == NULL )
				{
					std::cout << "DTrackSDK fatal error: invalid body id " << i << " or multiple index " << ind << std::endl;
					break;
				}

				if ( ! body->isTracked() )
				{
					std::cout << "bod id " << body->id << " " << body->idMultiple << " not tracked" << std::endl;
				}
				else
				{
					std::cout << "bod id " << body->id << " " << body->idMultiple << " qu " << body->quality
					          << " loc " << body->loc[ 0 ] << " " << body->loc[ 1 ] << " " << body->loc[ 2 ]
					          << " rot " << body->rot[ 0 ] << " " << body->rot[ 1 ] << " " << body->rot[ 2 ]
					          << " "     << body->rot[ 3 ] << " " << body->rot[ 4 ] << " " << body->rot[ 5 ]
					          << " "     << body->rot[ 6 ] << " " << body->rot[ 7 ] << " " << body->rot[ 8 ]
				   	       << std::endl;

					DTrackQuaternion quat = body->getQuaternion();
					std::cout << "bod id " << body->id << " " << body->idMultiple << " quatw " << quat.w
					          << " quatxyz " << quat.x << " " << quat.y << " " << quat.z << std::endl;
				}
			}
		}
	}

	// System status:
	if ( ! dt->isStatusAvailable() )
	{
		std::cout << "no system status data" << std::endl;
	}
	else
	{
		const DTrackStatus* status = dt->getStatus();
		if ( status == NULL )
		{
			std::cout << "DTrackSDK fatal error: invalid system status" << std::endl;
		}
		else
		{
			// general status values
			std::cout << "status gen nc " << status->numCameras
			          << " nb " << status->numTrackedBodies << " nm " << status->numTrackedMarkers << std::endl;

			// message statistics
			std::cout << "status msg nce " << status->numCameraErrorMessages << " ncw " << status->numCameraWarningMessages
			          << " noe " << status->numOtherErrorMessages << " now " << status->numOtherWarningMessages
			          << " ni " << status->numInfoMessages << std::endl;

			// camera status values
			for ( int i = 0; i < status->numCameras; i++ )
			{
				std::cout << "status cam " << status->cameraStatus[ i ].idCamera
				          << " ns " << status->cameraStatus[ i ].numReflections
				          << " nu " << status->cameraStatus[ i ].numReflectionsUsed
				          << " mi " << status->cameraStatus[ i ].maxIntensity << std::endl;
			}
		}
	}
}


/**
 * \brief Prints error messages to console.
 *
 * @return No error occured?
 */
static bool data_error_to_console()
{
	bool ret = true;

	if ( dt->getLastDataError() != DTrackSDK::ERR_NONE )
	{
		if ( dt->getLastDataError() == DTrackSDK::ERR_TIMEOUT )
		{
			std::cout << "--- timeout while waiting for tracking data" << std::endl;
		}
		else if ( dt->getLastDataError() == DTrackSDK::ERR_NET )
		{
			std::cout << "--- error while receiving tracking data" << std::endl;
		}
		else if ( dt->getLastDataError() == DTrackSDK::ERR_PARSE )
		{
			std::cout << "--- error while parsing tracking data" << std::endl;
		}

		ret = false;
	}

	if ( dt->getLastServerError() != DTrackSDK::ERR_NONE )
	{
		if ( dt->getLastServerError() == DTrackSDK::ERR_TIMEOUT )
		{
			std::cout << "--- timeout while waiting for Controller command" << std::endl;
		}
		else if ( dt->getLastServerError() == DTrackSDK::ERR_NET )
		{
			std::cout << "--- error while receiving Controller command" << std::endl;
		}
		else if ( dt->getLastServerError() == DTrackSDK::ERR_PARSE )
		{
			std::cout << "--- error while parsing Controller command" << std::endl;
		}

		ret = false;
	}

	return ret;
}


/**
 * \brief Prints ATC messages to console.
 */
static void messages_to_console()
{
	while ( dt->getMessage() )
	{
		std::cout << "ATC message: \"" << dt->getMessageStatus() << "\" \"" << dt->getMessageMsg() << "\"" << std::endl;
	}
}

