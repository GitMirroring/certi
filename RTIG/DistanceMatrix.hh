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
			int distance; // The distance to the distant federate
			int selfNullDistance; // If positive, issues a null message to the sending federate at
								   // current time + selfNullDistance
			FederateHandle federateHandle;
			std::string federateName;
		};

		/**
		 * Holds a distance matrix, that is a matrix containing the minimum time elapsed before
		 * an event produced in a federate can influence another federate.
		 * When receiving a null message, the RTIG performs a lookup on the matrix and sends the
		 * appropriate value to each federate.
		 * A null message can also be issued to the sending federate on behalf of the receiving federate.
		 * For instance, if fed2 is sending a null message at time t, then :
		 * fed1 will receive it at t+5
		 * fed3 will receive it at t+7
		 * fed4 will receive it at t+8
		 * fed2 will receive it at t+8 on behalf of fed3
		 * fed2 will receive it at t+8 on behalf of fed4
		 *
		 *
		 * The matrix is of the form
		 *
		 *
		 * 			fed1	fed2	fed3	fed4
		 *	fed1	X/X		2/5		3/5		4/X
		 *	fed2	5/X		X/X		7/8		8/8
		 *	fed3	9/X		10/X	X/12	12/12
		 *	fed4	13/1	14/X	15/X	X/X
		 *
		 *  with X being the lookahead of the federate.
		 *
		 *	and is loaded from a file that is of the form
		 *	
		 *	4
		 *	fed1;fed2;fed 3;fed4
		 *	-1 -1 2 5 3 5 4 -1
		 *	5 -1 -1 -1 7 8 8 8
		 *	9 -1 10 -1 11 12 12 12
		 *	13 1 14 -1 15 -1 -1 -1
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

				int getFederateIndex(std::string federateName);

				int getFederateIndex(FederateHandle federateHandle);

				void removeFederate(FederateHandle federateHandle);

				void displayMatrix();

				int getMatrixSize();
			private:
				
				int matrixSize;

				// The distance matrix
				cell*** matrix;

				// From federate name to index
				std::map<std::string, int> nameToIndex;

				// From federate handle to index
				std::map<FederateHandle, int> handleToIndex;

				void initializeMatrix(int size);


		};
	}
}

#endif
