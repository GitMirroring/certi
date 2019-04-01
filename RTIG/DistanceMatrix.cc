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
#include <algorithm>
#include <map>
#include <iostream>
#include <cstring>


using std::string;
using std::vector;
using std::map;
using std::endl;
using std::cout;

namespace certi {
	namespace rtig {

static PrettyDebug DNULL("RTIG_NULLMSG", "[RTIG NULL MSG]");


		DistanceMatrix::DistanceMatrix(std::string federationName)
		{
			std::ifstream graphFile (federationName + ".grade");
			if(!graphFile.is_open())
				throw RTIinternalError("The graph file couldn't be opened or does not exist.");
			Debug(DNULL, pdDebug) << "Opened GRADE file " << federationName << ".grade" << endl;
			string stringBuffer;
			std::getline(graphFile, stringBuffer);
			// Reserve memspace for the matrix
			initializeMatrix(std::stoi(stringBuffer));


			// Slicing by semicolons
			std::getline(graphFile, stringBuffer);
			std::stringstream ss(stringBuffer);

			int i = 0;
			while(std::getline(ss, stringBuffer, ';'))
			{
				nameToIndex[stringBuffer] = i++;
			}

			// Then slicing by spaces
			for (int i = 0; i < matrixSize; i++)
			{
				std::getline(graphFile, stringBuffer);
				std::stringstream ss(stringBuffer);
				for (int j = 0; j < matrixSize; j++)
				{
					std::getline(ss, stringBuffer, ' ');
					cell* tmp = new cell();
					auto readValue  = std::stof(stringBuffer);
					// A negative value pictures the infinity
					if (readValue <= 0)
					{
						tmp->distance = std::numeric_limits<double>::infinity();
					}
					else 
					{
						tmp->distance = readValue;
					}

					// Place the cell on the matrix
					matrix[i][j] = tmp;
				}
			}

			graphFile.close();

			//Finally, initialize the null array
			nullSentFrom = new bool[matrixSize];
			std::fill_n(nullSentFrom, matrixSize, false);
			
		}

		DistanceMatrix::~DistanceMatrix()
		{
			for (int i = 0; i < matrixSize; i++)
			{
				for (int j = 0; j < matrixSize; j++)
					delete matrix[i][j];

				delete[] matrix[i];
			}

			delete[] matrix;

			delete[] nullSentFrom;
		}

		cell** DistanceMatrix::getDistanceForFederate(FederateHandle federateHandle)
		{
			return matrix[getFederateIndex(federateHandle)];
		}

		bool DistanceMatrix::federateAlreadySentInfinity(FederateHandle federateHandle)
		{
			return nullSentFrom[getFederateIndex(federateHandle)];
		}

		void DistanceMatrix::setFederateHasSentInfinity(FederateHandle federateHandle)
		{
			nullSentFrom[getFederateIndex(federateHandle)] = true;
		}

		void DistanceMatrix::addFederate(FederateHandle federateHandle,
				string federateName)
		{
			// Identify where the federate should be placed
			// Initialize the handle to index conversion to avoid
			// using strings for search.
			//
			Debug(DNULL, pdDebug) << "Adding federate " << federateName << " to the matrix" << endl;

			int index = getFederateIndex(federateName);
			if (index < 0)
				throw RTIinternalError("Cannot locate the federate in the matrix distance");

			handleToIndex[federateHandle] = index;	
			for(int i = 0; i < matrixSize; i++)
			{
				cell* tmp = matrix[i][index];
				tmp->federateHandle = federateHandle;
				tmp->federateName = federateName;
			}
		}

		void DistanceMatrix::initializeMatrix(int size)
		{
			matrixSize = size;

			matrix = new cell**[size];
			for (int i = 0; i < size; ++i)
			{
				matrix[i] = new cell*[size];
			}
		}

		void DistanceMatrix::displayMatrix()
		{
			for (int i = 0; i < matrixSize; i++)
			{
				for (int j = 0; j < matrixSize; j++)
				{
					cout << matrix[i][j]->distance;
					cout << '/';
					cout << matrix[i][j]->federateHandle;
					cout << '/';
					if (!matrix[i][j]->federateName.empty())
						cout << matrix[i][j]->federateName;
					cout << '\t';
				}
				cout << endl;
			}
		}

		int DistanceMatrix::getFederateIndex(std::string federateName)
		{
			return nameToIndex.find(federateName)->second;
		}

		int DistanceMatrix::getFederateIndex(FederateHandle federateHandle)
		{
			return handleToIndex.find(federateHandle)->second;
		}


		int DistanceMatrix::getMatrixSize() {  return matrixSize; }
	}
}
