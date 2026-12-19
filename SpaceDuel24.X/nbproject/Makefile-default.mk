#
# Generated Makefile - do not edit!
#
# Edit the Makefile in the project folder instead (../Makefile). Each target
# has a -pre and a -post target defined where you can add customized code.
#
# This makefile implements configuration specific macros and targets.


# Include project Makefile
ifeq "${IGNORE_LOCAL}" "TRUE"
# do not include local makefile. User is passing all local related variables already
else
include Makefile
# Include makefile containing local settings
ifeq "$(wildcard nbproject/Makefile-local-default.mk)" "nbproject/Makefile-local-default.mk"
include nbproject/Makefile-local-default.mk
endif
endif

# Environment
MKDIR=gnumkdir -p
RM=rm -f 
MV=mv 
CP=cp 

# Macros
CND_CONF=default
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
IMAGE_TYPE=debug
OUTPUT_SUFFIX=elf
DEBUGGABLE_SUFFIX=elf
FINAL_IMAGE=${DISTDIR}/SpaceDuel24.X.${IMAGE_TYPE}.${OUTPUT_SUFFIX}
else
IMAGE_TYPE=production
OUTPUT_SUFFIX=hex
DEBUGGABLE_SUFFIX=elf
FINAL_IMAGE=${DISTDIR}/SpaceDuel24.X.${IMAGE_TYPE}.${OUTPUT_SUFFIX}
endif

ifeq ($(COMPARE_BUILD), true)
COMPARISON_BUILD=-mafrlcsj
else
COMPARISON_BUILD=
endif

# Object Directory
OBJECTDIR=build/${CND_CONF}/${IMAGE_TYPE}

# Distribution Directory
DISTDIR=dist/${CND_CONF}/${IMAGE_TYPE}

# Source Files Quoted if spaced
SOURCEFILES_QUOTED_IF_SPACED=../code/app/game.c ../code/app/view.c ../code/app/main.c ../code/audio/audio.c ../code/board/board.c ../code/board/config_bits.c ../code/display/renderer.c ../code/display/st7796.c ../code/drivers/adc.c ../code/drivers/spi.c ../code/joystick/joystick.c

# Object Files Quoted if spaced
OBJECTFILES_QUOTED_IF_SPACED=${OBJECTDIR}/_ext/1425171858/game.o ${OBJECTDIR}/_ext/1425171858/view.o ${OBJECTDIR}/_ext/1425171858/main.o ${OBJECTDIR}/_ext/504552675/audio.o ${OBJECTDIR}/_ext/505294835/board.o ${OBJECTDIR}/_ext/505294835/config_bits.o ${OBJECTDIR}/_ext/1876839055/renderer.o ${OBJECTDIR}/_ext/1876839055/st7796.o ${OBJECTDIR}/_ext/2125438744/adc.o ${OBJECTDIR}/_ext/2125438744/spi.o ${OBJECTDIR}/_ext/1124241679/joystick.o
POSSIBLE_DEPFILES=${OBJECTDIR}/_ext/1425171858/game.o.d ${OBJECTDIR}/_ext/1425171858/view.o.d ${OBJECTDIR}/_ext/1425171858/main.o.d ${OBJECTDIR}/_ext/504552675/audio.o.d ${OBJECTDIR}/_ext/505294835/board.o.d ${OBJECTDIR}/_ext/505294835/config_bits.o.d ${OBJECTDIR}/_ext/1876839055/renderer.o.d ${OBJECTDIR}/_ext/1876839055/st7796.o.d ${OBJECTDIR}/_ext/2125438744/adc.o.d ${OBJECTDIR}/_ext/2125438744/spi.o.d ${OBJECTDIR}/_ext/1124241679/joystick.o.d

# Object Files
OBJECTFILES=${OBJECTDIR}/_ext/1425171858/game.o ${OBJECTDIR}/_ext/1425171858/view.o ${OBJECTDIR}/_ext/1425171858/main.o ${OBJECTDIR}/_ext/504552675/audio.o ${OBJECTDIR}/_ext/505294835/board.o ${OBJECTDIR}/_ext/505294835/config_bits.o ${OBJECTDIR}/_ext/1876839055/renderer.o ${OBJECTDIR}/_ext/1876839055/st7796.o ${OBJECTDIR}/_ext/2125438744/adc.o ${OBJECTDIR}/_ext/2125438744/spi.o ${OBJECTDIR}/_ext/1124241679/joystick.o

# Source Files
SOURCEFILES=../code/app/game.c ../code/app/view.c ../code/app/main.c ../code/audio/audio.c ../code/board/board.c ../code/board/config_bits.c ../code/display/renderer.c ../code/display/st7796.c ../code/drivers/adc.c ../code/drivers/spi.c ../code/joystick/joystick.c



CFLAGS=
ASFLAGS=
LDLIBSOPTIONS=

############# Tool locations ##########################################
# If you copy a project from one host to another, the path where the  #
# compiler is installed may be different.                             #
# If you open this project with MPLAB X in the new host, this         #
# makefile will be regenerated and the paths will be corrected.       #
#######################################################################
# fixDeps replaces a bunch of sed/cat/printf statements that slow down the build
FIXDEPS=fixDeps

.build-conf:  ${BUILD_SUBPROJECTS}
ifneq ($(INFORMATION_MESSAGE), )
	@echo $(INFORMATION_MESSAGE)
endif
	${MAKE}  -f nbproject/Makefile-default.mk ${DISTDIR}/SpaceDuel24.X.${IMAGE_TYPE}.${OUTPUT_SUFFIX}

MP_PROCESSOR_OPTION=24FJ64GA002
MP_LINKER_FILE_OPTION=,--script=p24FJ64GA002.gld
# ------------------------------------------------------------------------------------
# Rules for buildStep: compile
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
${OBJECTDIR}/_ext/1425171858/game.o: ../code/app/game.c  .generated_files/flags/default/b31ffcbc965eeef6ecf0ca88d966c3fa89b9d9ee .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/1425171858" 
	@${RM} ${OBJECTDIR}/_ext/1425171858/game.o.d 
	@${RM} ${OBJECTDIR}/_ext/1425171858/game.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/app/game.c  -o ${OBJECTDIR}/_ext/1425171858/game.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/1425171858/game.o.d"      -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1    -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/1425171858/view.o: ../code/app/view.c  .generated_files/flags/default/c50ad5d5f9569380a18a190fca4429f77423c677 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/1425171858"
	@${RM} ${OBJECTDIR}/_ext/1425171858/view.o.d
	@${RM} ${OBJECTDIR}/_ext/1425171858/view.o
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/app/view.c  -o ${OBJECTDIR}/_ext/1425171858/view.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/1425171858/view.o.d"      -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1    -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"

${OBJECTDIR}/_ext/1425171858/main.o: ../code/app/main.c  .generated_files/flags/default/4a24a855662d914a0c20672ffebeb8edf3de91e0 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/1425171858" 
	@${RM} ${OBJECTDIR}/_ext/1425171858/main.o.d 
	@${RM} ${OBJECTDIR}/_ext/1425171858/main.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/app/main.c  -o ${OBJECTDIR}/_ext/1425171858/main.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/1425171858/main.o.d"      -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1    -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/504552675/audio.o: ../code/audio/audio.c  .generated_files/flags/default/6964bd76dfd34ef40da14a38f409ae789eea1608 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/504552675" 
	@${RM} ${OBJECTDIR}/_ext/504552675/audio.o.d 
	@${RM} ${OBJECTDIR}/_ext/504552675/audio.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/audio/audio.c  -o ${OBJECTDIR}/_ext/504552675/audio.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/504552675/audio.o.d"      -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1    -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/505294835/board.o: ../code/board/board.c  .generated_files/flags/default/3a541f363fa3e22cf43a74f04f8f9ad810e1d34c .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/505294835" 
	@${RM} ${OBJECTDIR}/_ext/505294835/board.o.d 
	@${RM} ${OBJECTDIR}/_ext/505294835/board.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/board/board.c  -o ${OBJECTDIR}/_ext/505294835/board.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/505294835/board.o.d"      -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1    -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/505294835/config_bits.o: ../code/board/config_bits.c  .generated_files/flags/default/c8a62ae744b0deb40e6e12194054eb3e26ee707f .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/505294835" 
	@${RM} ${OBJECTDIR}/_ext/505294835/config_bits.o.d 
	@${RM} ${OBJECTDIR}/_ext/505294835/config_bits.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/board/config_bits.c  -o ${OBJECTDIR}/_ext/505294835/config_bits.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/505294835/config_bits.o.d"      -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1    -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"

${OBJECTDIR}/_ext/1876839055/renderer.o: ../code/display/renderer.c  .generated_files/flags/default/fd2f61325ba26c44c9a9c04aa0c5ef756861cb4a .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/1876839055" 
	@${RM} ${OBJECTDIR}/_ext/1876839055/renderer.o.d 
	@${RM} ${OBJECTDIR}/_ext/1876839055/renderer.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/display/renderer.c  -o ${OBJECTDIR}/_ext/1876839055/renderer.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/1876839055/renderer.o.d"      -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1    -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/1876839055/st7796.o: ../code/display/st7796.c  .generated_files/flags/default/81bfd05af8e5462ddfe57d7214797c688c58ebfe .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/1876839055"
	@${RM} ${OBJECTDIR}/_ext/1876839055/st7796.o.d
	@${RM} ${OBJECTDIR}/_ext/1876839055/st7796.o
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/display/st7796.c  -o ${OBJECTDIR}/_ext/1876839055/st7796.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/1876839055/st7796.o.d"      -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1    -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"

${OBJECTDIR}/_ext/2125438744/adc.o: ../code/drivers/adc.c  .generated_files/flags/default/da06ed7652057ad43ee7fac1295b2c0c4de5ac8 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/2125438744" 
	@${RM} ${OBJECTDIR}/_ext/2125438744/adc.o.d 
	@${RM} ${OBJECTDIR}/_ext/2125438744/adc.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/drivers/adc.c  -o ${OBJECTDIR}/_ext/2125438744/adc.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/2125438744/adc.o.d"      -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1    -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/2125438744/spi.o: ../code/drivers/spi.c  .generated_files/flags/default/d699c5e80d8651d60e6954a05a8ef26f6707d86b .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/2125438744" 
	@${RM} ${OBJECTDIR}/_ext/2125438744/spi.o.d
	@${RM} ${OBJECTDIR}/_ext/2125438744/spi.o
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/drivers/spi.c  -o ${OBJECTDIR}/_ext/2125438744/spi.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/2125438744/spi.o.d"      -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1    -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/1124241679/joystick.o: ../code/joystick/joystick.c  .generated_files/flags/default/c780d79cf1c05012644cf6713b1f94c9ae83d328 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/1124241679" 
	@${RM} ${OBJECTDIR}/_ext/1124241679/joystick.o.d 
	@${RM} ${OBJECTDIR}/_ext/1124241679/joystick.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/joystick/joystick.c  -o ${OBJECTDIR}/_ext/1124241679/joystick.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/1124241679/joystick.o.d"      -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1    -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
else
${OBJECTDIR}/_ext/1425171858/game.o: ../code/app/game.c  .generated_files/flags/default/4e941f22e9e5233cd80ac9b3956ad452fdf0246b .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/1425171858" 
	@${RM} ${OBJECTDIR}/_ext/1425171858/game.o.d 
	@${RM} ${OBJECTDIR}/_ext/1425171858/game.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/app/game.c  -o ${OBJECTDIR}/_ext/1425171858/game.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/1425171858/game.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"

${OBJECTDIR}/_ext/1425171858/view.o: ../code/app/view.c  .generated_files/flags/default/c2a7da0af9e962d9707b58874bb3c3034c8cfc35 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/1425171858"
	@${RM} ${OBJECTDIR}/_ext/1425171858/view.o.d
	@${RM} ${OBJECTDIR}/_ext/1425171858/view.o
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/app/view.c  -o ${OBJECTDIR}/_ext/1425171858/view.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/1425171858/view.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/1425171858/main.o: ../code/app/main.c  .generated_files/flags/default/ff24361a951a6b778d060c2551a97f81246e0d63 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/1425171858" 
	@${RM} ${OBJECTDIR}/_ext/1425171858/main.o.d 
	@${RM} ${OBJECTDIR}/_ext/1425171858/main.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/app/main.c  -o ${OBJECTDIR}/_ext/1425171858/main.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/1425171858/main.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/504552675/audio.o: ../code/audio/audio.c  .generated_files/flags/default/8bb6bf11cb535fe1948fe2069a49cd4e445b2d98 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/504552675" 
	@${RM} ${OBJECTDIR}/_ext/504552675/audio.o.d 
	@${RM} ${OBJECTDIR}/_ext/504552675/audio.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/audio/audio.c  -o ${OBJECTDIR}/_ext/504552675/audio.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/504552675/audio.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/505294835/board.o: ../code/board/board.c  .generated_files/flags/default/bf18cf493cb99478f129a279ec984e84988a417c .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/505294835" 
	@${RM} ${OBJECTDIR}/_ext/505294835/board.o.d 
	@${RM} ${OBJECTDIR}/_ext/505294835/board.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/board/board.c  -o ${OBJECTDIR}/_ext/505294835/board.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/505294835/board.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/505294835/config_bits.o: ../code/board/config_bits.c  .generated_files/flags/default/34e2bd3015bdcd530906f1927ff9884dc4f2d8d .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/505294835" 
	@${RM} ${OBJECTDIR}/_ext/505294835/config_bits.o.d 
	@${RM} ${OBJECTDIR}/_ext/505294835/config_bits.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/board/config_bits.c  -o ${OBJECTDIR}/_ext/505294835/config_bits.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/505294835/config_bits.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	

${OBJECTDIR}/_ext/1876839055/renderer.o: ../code/display/renderer.c  .generated_files/flags/default/72c43660cd6e26fe9e88a3e42789c319e620b12c .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/1876839055" 
	@${RM} ${OBJECTDIR}/_ext/1876839055/renderer.o.d 
	@${RM} ${OBJECTDIR}/_ext/1876839055/renderer.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/display/renderer.c  -o ${OBJECTDIR}/_ext/1876839055/renderer.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/1876839055/renderer.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"

${OBJECTDIR}/_ext/1876839055/st7796.o: ../code/display/st7796.c  .generated_files/flags/default/6f2b060e61b5c4fe5de73b062bafb719daf660b .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/1876839055"
	@${RM} ${OBJECTDIR}/_ext/1876839055/st7796.o.d
	@${RM} ${OBJECTDIR}/_ext/1876839055/st7796.o
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/display/st7796.c  -o ${OBJECTDIR}/_ext/1876839055/st7796.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/1876839055/st7796.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/2125438744/adc.o: ../code/drivers/adc.c  .generated_files/flags/default/f62bcd6f00c031832494886a4f499c994427a4db .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/2125438744" 
	@${RM} ${OBJECTDIR}/_ext/2125438744/adc.o.d 
	@${RM} ${OBJECTDIR}/_ext/2125438744/adc.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/drivers/adc.c  -o ${OBJECTDIR}/_ext/2125438744/adc.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/2125438744/adc.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/2125438744/spi.o: ../code/drivers/spi.c  .generated_files/flags/default/38854d01cb9fb107011336bd7fe28097c18d9a6b .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/2125438744" 
	@${RM} ${OBJECTDIR}/_ext/2125438744/spi.o.d
	@${RM} ${OBJECTDIR}/_ext/2125438744/spi.o
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/drivers/spi.c  -o ${OBJECTDIR}/_ext/2125438744/spi.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/2125438744/spi.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/_ext/1124241679/joystick.o: ../code/joystick/joystick.c  .generated_files/flags/default/857f0a63ac76750a238539f020c3e3474761c883 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/1124241679" 
	@${RM} ${OBJECTDIR}/_ext/1124241679/joystick.o.d 
	@${RM} ${OBJECTDIR}/_ext/1124241679/joystick.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  ../code/joystick/joystick.c  -o ${OBJECTDIR}/_ext/1124241679/joystick.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/_ext/1124241679/joystick.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O1 -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
endif

# ------------------------------------------------------------------------------------
# Rules for buildStep: assemble
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
else
endif

# ------------------------------------------------------------------------------------
# Rules for buildStep: assemblePreproc
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
else
endif

# ------------------------------------------------------------------------------------
# Rules for buildStep: link
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
${DISTDIR}/SpaceDuel24.X.${IMAGE_TYPE}.${OUTPUT_SUFFIX}: ${OBJECTFILES}  nbproject/Makefile-${CND_CONF}.mk    
	@${MKDIR} ${DISTDIR} 
	${MP_CC} $(MP_EXTRA_LD_PRE)  -o ${DISTDIR}/SpaceDuel24.X.${IMAGE_TYPE}.${OUTPUT_SUFFIX}  ${OBJECTFILES_QUOTED_IF_SPACED}      -mcpu=$(MP_PROCESSOR_OPTION)        -D__DEBUG=__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)      -Wl,,,--defsym=__MPLAB_BUILD=1,--defsym=__MPLAB_DEBUG=1,--defsym=__DEBUG=1,-D__DEBUG=__DEBUG,--defsym=__MPLAB_DEBUGGER_SIMULATOR=1,$(MP_LINKER_FILE_OPTION),--stack=16,--check-sections,--data-init,--pack-data,--handles,--isr,--no-gc-sections,--fill-upper=0,--stackguard=16,--no-force-link,--smart-io,-Map="${DISTDIR}/${PROJECTNAME}.${IMAGE_TYPE}.map",--report-mem,--memorysummary,${DISTDIR}/memoryfile.xml$(MP_EXTRA_LD_POST)  -mdfp="${DFP_DIR}/xc16" 
	
else
${DISTDIR}/SpaceDuel24.X.${IMAGE_TYPE}.${OUTPUT_SUFFIX}: ${OBJECTFILES}  nbproject/Makefile-${CND_CONF}.mk   
	@${MKDIR} ${DISTDIR} 
	${MP_CC} $(MP_EXTRA_LD_PRE)  -o ${DISTDIR}/SpaceDuel24.X.${IMAGE_TYPE}.${DEBUGGABLE_SUFFIX}  ${OBJECTFILES_QUOTED_IF_SPACED}      -mcpu=$(MP_PROCESSOR_OPTION)        -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -Wl,,,--defsym=__MPLAB_BUILD=1,$(MP_LINKER_FILE_OPTION),--stack=16,--check-sections,--data-init,--pack-data,--handles,--isr,--no-gc-sections,--fill-upper=0,--stackguard=16,--no-force-link,--smart-io,-Map="${DISTDIR}/${PROJECTNAME}.${IMAGE_TYPE}.map",--report-mem,--memorysummary,${DISTDIR}/memoryfile.xml$(MP_EXTRA_LD_POST)  -mdfp="${DFP_DIR}/xc16" 
	${MP_CC_DIR}\\xc16-bin2hex ${DISTDIR}/SpaceDuel24.X.${IMAGE_TYPE}.${DEBUGGABLE_SUFFIX} -a  -omf=elf   -mdfp="${DFP_DIR}/xc16" 
	
endif


# Subprojects
.build-subprojects:


# Subprojects
.clean-subprojects:

# Clean Targets
.clean-conf: ${CLEAN_SUBPROJECTS}
	${RM} -r ${OBJECTDIR}
	${RM} -r ${DISTDIR}
