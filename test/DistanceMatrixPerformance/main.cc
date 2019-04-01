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

#include <config.h>
#include "FederateUnit.hh"

int main (int argc, char** argv)
{
	//FederateUnit fed(L"DistanceMatrixTesting", 0);
	int index = 5;
	pid_t pid;
	for(int i = 0; i <= index-1; i++)
	{
		pid = fork();

		  // Still in the parent process. continue iterating.
		if (pid == 0)
		{
			continue;
		}
		  // In the child process. Create the federate and run it.
		else if (pid > 0)
		{
			FederateUnit fed(L"DistanceMatrixTesting", i, false, index - i);
			break;
		}
	}
		pid = fork();
		if (pid < 0)
			// Last federate needs to know that he'll not publish anything
			FederateUnit fed(L"DistanceMatrixTesting", index-1, true, 1);
	
	return 0;
}
