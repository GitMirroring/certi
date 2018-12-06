include_directories(BEFORE
  ${CMAKE_SOURCE_DIR}/libCERTI 
  ${CMAKE_SOURCE_DIR}/test/libgraphc
  ${CMAKE_SOURCE_DIR}/include/
  ${CMAKE_SOURCE_DIR}/include/ieee1516-2010
  ${CMAKE_BINARY_DIR}/include/ieee1516-2010)
  #${CMAKE_SOURCE_DIR}/include/hla-1_3
  #${CMAKE_BINARY_DIR}/include/hla_1_3)
include_directories(${CERTI_SOURCE_DIR}/libHLA)

if (WIN32)
   add_definitions(-DHAVE_STRING_H)
endif (WIN32)

find_program(GENGETOPT_PROGRAM NAMES gengetopt)
if (GENGETOPT_PROGRAM)
	set(GGOFILE ${CMAKE_CURRENT_SOURCE_DIR}/DistanceMatrix.ggo)
	add_custom_target(GenDMCmdline
					COMMAND ${GENGETOPT_PROGRAM} --no-handle-error --show-required -i ${GGOFILE}
					DEPENDS ${GGOFILE}
					WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
					COMMENT "Regenerate Billard command line C files -- (from ${GGOFILE})"
					)
endif(GENGETOPT_PROGRAM)
set(DistanceMatrix_SRCS
	Billard_cmdline.c Billard_cmdline.h)

if (CMAKE_COMPILER_IS_GNUCC) 
	message(STATUS "INHIBIT Compiler (GCC) warning for gengetopt generated files: ${DistanceMatrixTesting_SRCS_generated}.")
	set_source_files_properties(${DistanceMatrixTesting_SRCS_generated}
							   PROPERTIES COMPILE_FLAGS "-w")
endif(CMAKE_COMPILER_IS_GNUCC)

if (MSVC)
	message(STATUS "INHIBIT Compiler (MSVC) warning for gengetopt generated files: ${DistanceMatrixTesting_SRCS_generated}.")
   set_source_files_properties(${rtig_SRCS_generated}
							   PROPERTIES COMPILE_FLAGS "-D_CRT_SECURE_NO_WARNINGS")
endif(MSVC)

########### next target ###############

set(DistanceMatrix_SRCS
	main.cc
	FederateUnit.cc
	FederateUnit.hh
  #${Billard_SRCS_generated} not ready [yet]
  )
  
add_executable(distanceMatrixTesting ${DistanceMatrix_SRCS})
target_link_libraries(distanceMatrixTesting RTI1516e FedTime1516e)  

install(TARGETS distanceMatrixTesting
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib)  
    
########### install files ###############
install(FILES
	DistanceMatrix.xml
	DistanceMatrixTesting.grade
  DESTINATION share/federations)
