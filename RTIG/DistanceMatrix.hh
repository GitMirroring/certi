// ----------------------------------------------------------------------------
// CERTI - HLA RunTime Infrastructure
// Copyright (C) 2002-2018  ISAE-SUPAERO & ONERA
//
// This file is part of CERTI
//
// CERTI is free software ; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation ; either version 2 of the License, or
// (at your option) any later version.
//
// CERTI is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY ; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program ; if not, write to the Free Software
// Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
//
// ----------------------------------------------------------------------------

#ifndef _CERTI_RTIG_DISTANCEMATRIX_HH
#define _CERTI_RTIG_DISTANCEMATRIX_HH
#include <fstream>
#include <vector>
#include <string>
#include <map>
#include <iostream>
#include <unordered_map>
#include <memory>

#include <libCERTI/PrettyDebug.hh>
#include <libCERTI/Exception.hh>

#include "Federate.hh"

namespace certi {
	namespace rtig {

		struct cell {
			double distance; // The distance to the distant federate
			FederateHandle federateHandle;
			std::string federateName;
		};

		/**
		 * Holds a distance matrix, that is a matrix containing the minimum time elapsed before
		 * an event produced in a federate can influence another federate.
		 * When receiving a null message, the RTIG performs a lookup on the matrix and sends the
		 * appropriate value to each federate.
		 * When a value of infinity is present in the matrix, the null message is only sent once
		 * to prevent the network from being flooded with messages that does not bring new information.
		 * For instance, if fed2 is sending a null message at time t, then :
		 * fed1 will receive it at t+5
		 * fed3 will receive it at t+7
		 * fed4 will receive it at t+8
		 *
		 *
		 * The matrix is of the form
		 *
		 *
		 * 			fed1	fed2	fed3	fed4
		 *	fed1	X		2		3		4
		 *	fed2	5		X		7		8
		 *	fed3	9		10		X		12
		 *	fed4	13		14		15		X
		 *
		 *  with X being the lookahead of the federate.
		 *
		 *	and is loaded from a file that is of the form
		 *	
		 *	4
		 *	fed1;fed2;fed 3;fed4
		 *	-1 2 3 4
		 *	5 -1 7 8
		 *	9 10 11 12 
		 *	13 14 15 -1
		 */


		class DistanceMatrix {
			public:

				/**
				 * Takes in the name of the federation and search for a file federationName.grade
				 * then load it.
				 */

				DistanceMatrix(std::string federationName);

				~DistanceMatrix();

				void addFederate(FederateHandle federateHandle, 
								 std::string federateName);

				cell** getDistanceForFederate(FederateHandle federateHandle);

				bool federateAlreadySentInfinity(FederateHandle federateHandle);

				void setFederateHasSentInfinity(FederateHandle federateHandle);

				int getFederateIndex(std::string federateName);

				int getFederateIndex(FederateHandle federateHandle);

				void displayMatrix();

				int getMatrixSize();
			private:
				
				int matrixSize;

				// The distance matrix
				cell*** matrix;

				// The array keeping track of sent null messages
				bool* nullSentFrom;

				// From federate name to index
				std::map<std::string, int> nameToIndex;

				// From federate handle to index
				std::map<FederateHandle, int> handleToIndex;

				void initializeMatrix(int size);


		};
	}
}

#endif
