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

#include "DistanceMatrix.hh"

#include <fstream>
#include <vector>
#include <string>
#include <map>
#include <iostream>
#include <cstring>


using std::string;
using std::vector;
using std::map;

namespace certi {
	namespace rtig {

		DistanceMatrix::DistanceMatrix(std::string federationName)
		{
			std::ifstream graphFile (federationName + ".grade");

			if(!graphFile.is_open())
				exit(1);
			string stringBuffer;
			std::getline(graphFile, stringBuffer);

			// Reserve memspace for the matrix
			initializeMatrix(std::stoi(stringBuffer));

			// Slicing by semicolons
			for (int i = 0; i < matrixSize; i++)
			{
				std::getline(graphFile, stringBuffer, ';');
				indexMap[stringBuffer] = i;
			}
			
			// Then slicing by spaces
			for (int i = 0; i < matrixSize; i++)
			{
				for (int j = 0; i < matrixSize; j++)
				{
					std::getline(graphFile, stringBuffer, ' ');
					cell* tmp = new cell();
					tmp->distance = std::stoi(stringBuffer);
					matrix[i][j] = tmp;
				}
			}
		}

		void DistanceMatrix::addFederate(FederateHandle federateHandle,
										string federateName)
		{
			// Identify where the federate should be placed
			int index = indexMap.find(federateName)->second;

			for(unsigned long i = 0; i < sizeof(matrix); i++)
			{
				cell* tmp = matrix[i][index];
				tmp->federateHandle = federateHandle;
				tmp->federateName = federateName;
			}
		}

		void DistanceMatrix::initializeMatrix(int size)
		{
			this->matrixSize = size;

			matrix = new cell**[size];
			for (int i = 0; i < size; ++i)
				matrix[i] = new cell*[size];
		}
	}
}
