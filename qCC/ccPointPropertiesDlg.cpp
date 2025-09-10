//##########################################################################
//#                                                                        #
//#                              CLOUDCOMPARE                              #
//#                                                                        #
//#  This program is free software; you can redistribute it and/or modify  #
//#  it under the terms of the GNU General Public License as published by  #
//#  the Free Software Foundation; version 2 or later of the License.      #
//#                                                                        #
//#  This program is distributed in the hope that it will be useful,       #
//#  but WITHOUT ANY WARRANTY; without even the implied warranty of        #
//#  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the          #
//#  GNU General Public License for more details.                          #
//#                                                                        #
//#          COPYRIGHT: EDF R&D / TELECOM ParisTech (ENST-TSI)             #
//#                                                                        #
//##########################################################################

#include "ccPointPropertiesDlg.h"

//Local
#include "ccCommon.h"
#include <ccColorTypes.h>
#include <QDebug>
#include <ccCoordinateSystem.h>
#include <ccHObjectCaster.h>

//qCC_gl
#include <ccGLWindowInterface.h>
#include <ccGuiParameters.h>

//qCC_db
#include <ccLog.h>
#include <ccPointCloud.h>
#include <ccGenericMesh.h>
#include <cc2DViewportLabel.h>
#include <cc2DLabel.h>
#include <ccSphere.h>
#include <ccPolyline.h>
#include "ccDBRoot.h"
#include "ui_AC_Access.h"
#include "ui_EP_Extra_paved_area.h"
#include "ui_DS_Downspout.h"
#include "ui_HR_Horizontal_reflector.h"
#include "ui_HP_Horizontal_reflector_point.h"
#include "ui_VS_Vertical_Signs.h"
#include "ui_IS_Intersections.h"
#include "ui_LT_Lighting_1.h"
#include "ui_LK_Links.h"
#include "ui_OP_Overpass.h"
#include "ui_RC_Railway_crossing.h"
#include "ui_RD_Roundabout.h"
#include "ui_RP_Road_marking_point.h"
#include "ui_SS_Sign_support.h"
#include "ui_TC_Traffic_calming_elements.h"
#include "ui_TL_Traffic_lights_1.h"
#include "ui_VM_Variable_message_panel.h"
#include "ui_MS_Milestones.h"
#include "ui_VL_Vertical_reflector.h"
#include "ui_z_value_evaluation.h"
#include "ui_Csv_Load.h"
#include "ui_TabelView.h"

//CCCoreLib
#include <ScalarField.h>
#include <QShortcut>

//Qt
#include <QInputDialog>
#include <QShortcut>

//System
#include <assert.h>
#include <mainwindow.h>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <ccGLMatrix.h> 

#include <fstream>
#include <sstream>
#include <vector>
#include <tuple>
#include <QString>
#include <QDesktopServices>
#include <QUrl>
#include <iostream>
#include <cstdlib>

#include <fstream>
#include <string>
#include <filesystem>
#include <exception>
#include <ccCameraParamEditDlg.h>
#include <cmath>
#include <qmath.h>
#include <ccGLWindow.h>
#include <ccReservedIDs.h>
#include <QMouseEvent>


ccPointPropertiesDlg::ccPointPropertiesDlg(ccPickingHub* pickingHub, QWidget* parent)
	: ccPointPickingGenericInterface(pickingHub, parent)
	, Ui::PointPropertiesDlg()
	, m_pickingMode(POINT_INFO)
{
	setupUi(this);

	connect(closeButton,				&QToolButton::clicked, this, &ccPointPropertiesDlg::onClose);
	connect(pointPropertiesButton,		&QToolButton::clicked, this, &ccPointPropertiesDlg::activatePointPropertiesDisplay);

	connect(AC_Access, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateAC_Access);
	connect(EP_Extra_paved_area, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateEP_Extra_paved_area);
	connect(DS_Downspout, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateDS_Downspout);
	connect(HP_Horizontal_reflector_point, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateHP_Horizontal_reflector_point);
	connect(VS_Vertical_Signs, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateVS_Vertical_Signs);
	connect(IS_Intersections, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateIS_Intersections);
	connect(LT_Lighting, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateLT_Lighting);
	connect(LK_Links, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateLK_Links);
	connect(OP_Overpass, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateOP_Overpass);
	connect(RC_Railway_crossing, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateRC_Railway_crossing);
	connect(RD_Roundabout, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateRD_Roundabout);
	connect(RP_Road_marking_point, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateRP_Road_marking_point);
	connect(SS_Sign_support, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateSS_Sign_support);

	connect(TC_Traffic_calming_elements, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateTC_Traffic_calming_elements);
	connect(TL_Traffic_lights, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateTL_Traffic_lights);
	connect(VM_Variable_message_panel, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateVM_Variable_message_panel);
	connect(VL_Vertical_reflector, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateVL_Vertical_reflector);
	connect(MS_Milestones, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateMS_Milestones);

	connect(polygon_point, &QToolButton::clicked, this, &ccPointPropertiesDlg::activatePolygon);
	connect(Image_button, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateImageZoom);
	connect(Increment_button, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateIncrement);
	connect(decrement_button, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateDecrement);
	connect(SnapPoint, &QToolButton::clicked, this, &ccPointPropertiesDlg::AddNewSphere);
	connect(deletePoint, &QToolButton::clicked, this, &ccPointPropertiesDlg::DeleteSelectedSphere);
	connect(GoogleMap_Button, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateGoogleMap);
	connect(Z_Value_Button, &QToolButton::clicked, this, &ccPointPropertiesDlg::Z_Value_Validation);
	connect(Grid_View_Button, &QToolButton::clicked, this, &ccPointPropertiesDlg::SearchLine);
	connect(refrence_button, &QToolButton::clicked, this, &ccPointPropertiesDlg::reference_sphere);
	connect(Create_Csv_Path, &QToolButton::clicked, this, &ccPointPropertiesDlg::Create_csv_path);

	connect(SaveCsvButton, &QToolButton::clicked, this, &ccPointPropertiesDlg::activateSaveCsvButton);

	connect(pointPointDistanceButton,	&QToolButton::clicked, this, &ccPointPropertiesDlg::activateDistanceDisplay);
	/*connect(pointsAngleButton,			&QToolButton::clicked, this, &ccPointPropertiesDlg::activateAngleDisplay);
	connect(rectZoneToolButton,			&QToolButton::clicked, this, &ccPointPropertiesDlg::activate2DZonePicking);
	connect(saveLabelButton,			&QToolButton::clicked, this, &ccPointPropertiesDlg::exportCurrentLabel);*/
	connect(razButton,					&QToolButton::clicked, this, &ccPointPropertiesDlg::initializeState);

	//for points picking
	m_label = new cc2DLabel();
	m_label->setSelected(true);

	//for 2D zone picking
	m_rect2DLabel = new cc2DViewportLabel();
	m_rect2DLabel->setVisible(false);	//=invalid
	m_rect2DLabel->setSelected(true);	//=closed

	addOverriddenShortcut(Qt::Key_A); //Access
	addOverriddenShortcut(Qt::Key_I); //IS_Intersections
	addOverriddenShortcut(Qt::Key_E); //EP_Extra_paved_area
	addOverriddenShortcut(Qt::Key_J); //VM_Variable_message_panel
	addOverriddenShortcut(Qt::Key_V); //VS_Vertical_Signs
	addOverriddenShortcut(Qt::Key_O); //OP_Overpass
	addOverriddenShortcut(Qt::Key_K); //LK_Links
	addOverriddenShortcut(Qt::Key_L); //LT_Lighting
	addOverriddenShortcut(Qt::Key_W); //VL_Vertical_reflector
	addOverriddenShortcut(Qt::Key_D); //DS_Downspout
	addOverriddenShortcut(Qt::Key_C); //RC_Railway_crossing
	addOverriddenShortcut(Qt::Key_N); //RD_Roundabout
	addOverriddenShortcut(Qt::Key_S); //SS_Sign_support
	addOverriddenShortcut(Qt::Key_P); //RP_Road_marking_point
	addOverriddenShortcut(Qt::Key_Q); //TC_Traffic_calming_elements
	addOverriddenShortcut(Qt::Key_Y); //MS_Milestones
	addOverriddenShortcut(Qt::Key_X); //HP_Horizontal_reflector_point
	addOverriddenShortcut(Qt::Key_B); //TL_Traffic_lights

	addOverriddenShortcut(Qt::Key_F); //Increment
	addOverriddenShortcut(Qt::Key_G); //Decrement
	addOverriddenShortcut(Qt::Key_U); //InformationDisplay
	addOverriddenShortcut(Qt::Key_M); //GoogleMap
	addOverriddenShortcut(Qt::Key_T); //Cut section
	addOverriddenShortcut(Qt::Key_H); //Current view
	addOverriddenShortcut(Qt::Key_R); //move(snap)

	connect(this, &ccOverlayDialog::shortcutTriggered, this, &ccPointPropertiesDlg::onShortcutTriggered);
}

ccPointPropertiesDlg::~ccPointPropertiesDlg()
{
	if (m_label)
		delete m_label;
	m_label = nullptr;

	if (m_rect2DLabel)
		delete m_rect2DLabel;
	m_rect2DLabel = nullptr;
}

bool ccPointPropertiesDlg::linkWith(ccGLWindowInterface* win)
{
	assert(m_label && m_rect2DLabel);

	ccGLWindowInterface* oldWin = m_associatedWin;

	if (!ccPointPickingGenericInterface::linkWith(win))
	{
		return false;
	}

	//old window?
	if (oldWin)
	{
		oldWin->removeFromOwnDB(m_label);
		oldWin->removeFromOwnDB(m_rect2DLabel);
		oldWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);
		oldWin->signalEmitter()->disconnect(this);
	}

	m_rect2DLabel->setVisible(false);	//=invalid
	m_rect2DLabel->setSelected(true);	//=closed
	m_label->clear();

	//new window?
	if (m_associatedWin)
	{
		m_associatedWin->addToOwnDB(m_label);
		m_associatedWin->addToOwnDB(m_rect2DLabel);
		connect(m_associatedWin->signalEmitter(), &ccGLWindowSignalEmitter::mouseMoved,			this, &ccPointPropertiesDlg::update2DZone);
		connect(m_associatedWin->signalEmitter(), &ccGLWindowSignalEmitter::leftButtonClicked,	this, &ccPointPropertiesDlg::processClickedPoint);
		connect(m_associatedWin->signalEmitter(), &ccGLWindowSignalEmitter::buttonReleased,		this, &ccPointPropertiesDlg::close2DZone);
	}

	return true;
}

bool ccPointPropertiesDlg::start()
{
	activatePointPropertiesDisplay();

	return ccPointPickingGenericInterface::start();
}

void ccPointPropertiesDlg::stop(bool state)
{
	assert(m_label && m_rect2DLabel);

	m_label->clear();
	m_rect2DLabel->setVisible(false);	//=invalid
	m_rect2DLabel->setSelected(true);	//=closed

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	ccPointPickingGenericInterface::stop(state);
}

void ccPointPropertiesDlg::onClose()
{
	stop(false);
}

void ccPointPropertiesDlg::activateAC_Access()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = true;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateAC_Access");
	m_active_bool = "bAccess";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(true);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);

}

void ccPointPropertiesDlg::activateEP_Extra_paved_area()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = true;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateEP_Extra_paved_area");
	m_active_bool = "bExtra_paved_area";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(true);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateDS_Downspout()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = true;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateDS_Downspout");
	m_active_bool = "bDownspout";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(true);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateHP_Horizontal_reflector_point()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = true;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateHP_Horizontal_reflector_point");
	m_active_bool = "bHorizontal_reflector_point ";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(true);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateVS_Vertical_Signs()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = true;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateVS_Vertical_Signs");
	m_active_bool = "bVertical_Signs";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(true);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateIS_Intersections()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = true;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateIS_Intersections");
	m_active_bool = "bIntersections";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(true);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateLT_Lighting()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = true;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateLT_Lighting");
	m_active_bool = "bLighting";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(true);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateLK_Links()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = true;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateLK_Links");
	m_active_bool = "bLinks";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(true);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateOP_Overpass()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = true;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateOP_Overpass");
	m_active_bool = "bOverpass";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(true);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateRC_Railway_crossing()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = true;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateRC_Railway_crossing");
	m_active_bool = "bRailway_crossing";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(true);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateRD_Roundabout()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = true;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateRD_Roundabout");
	m_active_bool = "bRoundabout";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(true);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateRP_Road_marking_point()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = true;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateRP_Road_marking_point");
	m_active_bool = "bRoad_marking_point";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(true);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateSS_Sign_support()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = true;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateSS_Sign_support");
	m_active_bool = "bSign_support";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(true);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateTC_Traffic_calming_elements()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = true;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateTC_Traffic_calming_elements");
	m_active_bool = "bTraffic_calming_elements";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(true);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateTL_Traffic_lights()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = true;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateTL_Traffic_lights");
	m_active_bool = "bTraffic_lights ";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(true);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateVM_Variable_message_panel()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = true;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateVM_Variable_message_panel");
	m_active_bool = "bVariable_message_panel";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(true);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateVL_Vertical_reflector()
{
	bVertical_reflector = true;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateVL_Vertical_reflector");
	m_active_bool = "bVariable_message_panel";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(true);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateMS_Milestones()
{
	bVertical_reflector = false;
	bMilestones = true;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating activateMS_Milestones");
	m_active_bool = "bMilestones";
	ccLog::Print(QString("m_active_bool: %1").arg(m_active_bool));

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(true);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activatePolygon()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("Entered into Cutsection button");
	pointPropertiesButton->setDown(false);
	
	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;

	SnapPoint->setDown(false);
	polygon_point->setDown(true);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);
	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
	ErrorFinding("Error in cuttsection 1");

	ccLog::Print("activatePolygon 1");
	MainWindow* mainWindow = dynamic_cast<MainWindow*>(parentWidget());
	
	if (mainWindow)
	{
		mainWindow->activateSegmentationMode();
	}
	else
	{
		ccLog::Print("MainWindow pointer is null!");
	}
	ErrorFinding("Error in cuttsection 2");
}

void ccPointPropertiesDlg::activateCsvReading()
{

}

void ccPointPropertiesDlg::activateImageZoom()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = true;
	Decrement = true;
	ImageZoom = true;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	pointPropertiesButton->setDown(false);


	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(true);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);

	std::vector<ccGLWindowInterface*> glWindows;
	MainWindow* mainWindow = MainWindow::TheInstance();
	mainWindow->GetGLWindows(glWindows);

	for (ccGLWindowInterface* win : glWindows)
	{
		if (win)
		{
			ccLog::Print(QString("Active window ID: %1").arg(win->getUniqueID()));
		}
	}
	//Pointing to view 3 
	for (ccGLWindowInterface* win : glWindows)
	{
		if (win && win->getUniqueID() == 3)
		{
			newtargetWin = dynamic_cast<ccGLWindow*>(win);

			if (newtargetWin)
			{
				ccLog::Print("Found 3D view with unique ID 3");

				newtargetWin->zoomGlobal();
				newtargetWin->refresh();
				newtargetWin->redraw();

				// If possible, show the widget associated with the window
				QWidget* viewWidget = dynamic_cast<QWidget*>(newtargetWin);
				if (viewWidget)
				{
					viewWidget->show();
				}
			}
			break; // Found the window, exit the loop
		}
		else if (win && win->getUniqueID() == 2)
		{
			m_Win2 = dynamic_cast<ccGLWindow*>(win);
		}
	}

	selected_Path = mainWindow->Data_Path + "/CC_Points";

	QString Image_Path_reference = mainWindow->Trajectory_Path;

	if (Image_Path_reference.isEmpty())
	{
		ccLog::Print("No file selected.");
		return;
	}

	ccLog::Print(QString("Selected file: %1").arg(Image_Path_reference));

	// Open the selected CSV file
	QFile file(Image_Path_reference);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open the file.");
		return;
	}

	QTextStream in(&file);

	// Read the CSV file line by line
	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(',', QString::SkipEmptyParts);

		// Check if we have enough columns (0 to 6)
		if (fields.size() >= 10)
		{
			QStringList rowData;
			for (int i = 0; i <= 10; ++i)
			{
				rowData.append(fields[i].trimmed());
			}
			dataList.append(rowData);
		}
	}

	file.close();

	int debugLineCount = 0;
	const int maxDebugLines = 5;
	// Print the mapped data using ccLog::Print for consistency
	for (const QStringList& row : dataList)
	{
		if (debugLineCount >= maxDebugLines)
		{
			break; // Stop after printing the maximum number of lines
		}

		QString rowString = row.join(", ");
		ccLog::Print(QString("Row: %1").arg(rowString));

		debugLineCount++;
	}

	ccLog::Print("image zoom");
	std::string directoryFilePath = "C:\\Required\\ImagePath.txt";
	std::string directoryPath;

	if (!std::filesystem::exists(directoryFilePath)) {
		ccLog::Error("Directory path file does not exist: " + QString::fromStdString(directoryFilePath));
		return;  // Exit if the file doesn't exist
	}

	try {
		std::ifstream infile(directoryFilePath);  // Open the file
		if (infile.is_open()) {
			std::getline(infile, directoryPath);  // Read the directory path from the file
			infile.close();  // Close the file

			// Ensure the directory path is valid
			if (directoryPath.empty()) {
				ccLog::Error("Directory path is empty after reading from the file.");
				return;  // Exit if the path is empty
			}

			// Log the directory path
			ccLog::Print(QString("Directory path read: %1").arg(QString::fromStdString(directoryPath)));
		}
		else {
			ccLog::Error("Failed to open directory path file.");
			return;  // Exit if unable to open the file
		}
	}
	catch (const std::exception& e) {
		ccLog::Error("Exception occurred while reading directory path: " + QString::fromStdString(e.what()));
		return;  // Exit on exception
	}
	catch (...) {
		ccLog::Error("Unknown exception occurred while reading directory path.");
		return;  // Exit on unknown exception
	}

	directoryPathName = QString::fromStdString(directoryPath);
	ccLog::Print(QString("path %1.").arg(directoryPathName));

}

void ccPointPropertiesDlg::activateIncrement()
{
	
	ccLog::Print("Entered into point activateIncrement method");
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = true;
	Decrement = false;
	ImageZoom = true;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(true);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	if (Stored_polyline)
	{
		newtargetWin->removeFromOwnDB(Stored_polyline);
		delete Stored_polyline;
		Stored_polyline = nullptr;
	}

	if (!currentView.isEmpty())
	{
		bool ok;
		int currentIntView = currentView.toInt(&ok);
		if (ok)
		{
			ErrorFinding(QString("INCREMENT 1 %1").arg(currentView));
			++currentIntView; // Increment the integer value
			currentView = QString::number(currentIntView);
			ccLog::Print(QString("Incremented currentView to: %1").arg(currentView));
		}
		else
		{
			ccLog::Error("currentView is not a valid integer.");
		}

		if (ImageZoom)
		{
			if (currentLabel != nullptr)
			{
				m_associatedWin->removeFromOwnDB(currentLabel);

				delete currentLabel;
				currentLabel = nullptr;
			}

			if (reference_sphere1 != nullptr)
			{
				m_associatedWin->removeFromOwnDB(reference_sphere1);
				m_associatedWin->redraw();
				m_associatedWin->refresh();

				delete reference_sphere1;
				reference_sphere1 = nullptr;
			}

			if (reference_sphere2 != nullptr)
			{
				newtargetWin->removeFromOwnDB(reference_sphere2);
				newtargetWin->redraw();
				newtargetWin->refresh();

				delete reference_sphere2;
				reference_sphere2 = nullptr;
			}

			for (const QStringList& row : dataList)
			{
				if (row.size() >= 6 && row[0].trimmed() == currentView)
				{
					ImageName = row[1].trimmed();
					headingInRadians = row[6].toDouble();
					heading = row[6].toDouble();
					//if (heading > 180)
					//{
					//	heading -= 180; // Subtract 180 if the condition is false
					//}

					/*heading -= 180;*/

					ErrorFinding("INCREMENT 2");
					ccLog::Print(QString("1st column value for current view %1: %2: %3").arg(currentView).arg(ImageName).arg(heading));
					break;
				}

				heading = qFloor(heading);
				XInRadians = -90.0;
				XInRadians = qFloor(XInRadians);
				ZInRadians = 0.0;
				ZInRadians = qFloor(ZInRadians);

				if (newtargetWin)
				{
					ccGLMatrixd mat = getMatrix();
					newtargetWin->signalEmitter()->blockSignals(true);
					newtargetWin->setBaseViewMat(mat);
					newtargetWin->signalEmitter()->blockSignals(false);
					newtargetWin->setFarClippingPlaneDepth(56);
					//newtargetWin->setNearClippingPlaneDepth(1.5);
					newtargetWin->setFov(100.0);
					newtargetWin->setPerspectiveState(true, true);

					newtargetWin->refresh();
					newtargetWin->redraw();
					//ErrorFinding("INCREMENT 3");
				}

				/*if (!m_associatedWin)
					return;

				ccGLMatrixd mat = getMatrix();
				m_associatedWin->signalEmitter()->blockSignals(true);
				m_associatedWin->setBaseViewMat(mat);
				m_associatedWin->signalEmitter()->blockSignals(false);
				m_associatedWin->setFarClippingPlaneDepth(56);
				m_associatedWin->setNearClippingPlaneDepth(1.5);
				m_associatedWin->setFov(80.0);
				m_associatedWin->setPerspectiveState(true,true);

				m_associatedWin->refresh();
				m_associatedWin->redraw();*/
			}

			ccLog::Print(QString("Picked point from shape file: %1").arg(pointCloud->getName()));

			unsigned int pointIndex = currentView.toUInt();
			ErrorFinding("INCREMENT 3");
			// Create the new label
			currentLabel = new cc2DLabel();
			currentLabel->addPickedPoint(pointCloud, pointIndex); // Use the incremented index

			//currentLabel->setPosition(x,y);
			currentLabel->setVisible(true);
			currentLabel->setName(QString::number(pointIndex));
			currentLabel->setDisplayedIn2D(false);
			currentLabel->displayPointLegend(true);
			currentLabel->setCollapsed(true);
			currentLabel->setPosition(x, y);

			m_associatedWin->addToOwnDB(currentLabel);
			m_associatedWin->redraw();
			ErrorFinding("INCREMENT 4");
			// Retrieve the position of the label
			if (currentLabel->size() > 0)
			{
				const cc2DLabel::PickedPoint& pickedPoint = currentLabel->getPickedPoint(0);
				CCVector3 P = pickedPoint.getPointPosition();
				bool showAbsolute = true;
				CCVector3d Pd = (showAbsolute ? pickedPoint.cloudOrVertices()->toGlobal3d(P) : P);

				m_selectedX = P.x;
				m_selectedY = P.y;
				m_selectedZ = P.z;

				// Print out the label's position for debugging
				ccLog::Print(QString("Label Position: (%1, %2, %3)")
					.arg(P.x, 0, 'f', 6)
					.arg(P.y, 0, 'f', 6)
					.arg(P.z, 0, 'f', 6));
			}
			else
			{
				ccLog::Error("Label does not have any picked points.");
			}

			onZoomButtonClicked();

			ErrorFinding("INCREMENT 5");
			exportPointsInsideBoundingBox(minCorner_1, maxCorner_1);
			ErrorFinding("INCREMENT 6");
			/*CCVector3d cameraPos = m_associatedWin->getViewportParameters().getCameraCenter();
			cameraPos.x = cameraPos.x - 3;
			cameraPos.y = cameraPos.y + 2;
			cameraPos.z = cameraPos.z + 6;
			m_associatedWin->setCameraPos(cameraPos);*/

			//if (newtargetWin)
			//{
			//	cameraPos.x -= 1;
			//	cameraPos.y -= 1;
			//	cameraPos.z += 8;

			//	// Log the new camera position
			//	ccLog::Print(QString("Camera Position After Update: (%1, %2, %3)")
			//		.arg(cameraPos.x)
			//		.arg(cameraPos.y)
			//		.arg(cameraPos.z));

			//	newtargetWin->signalEmitter()->blockSignals(true);
			//	newtargetWin->setCameraPos(cameraPos);
			//	newtargetWin->signalEmitter()->blockSignals(false);

			//	newtargetWin->redraw();
			//}

			onZoomClicked();
			ErrorFinding("INCREMENT 7");
			std::string pathFilename = "C:\\Temp\\Panorama.txt";
			/*std::string directoryPath = R"(\\10.15.1.22\Video 2\Teleqo_Tech\Project-32_NORWALK_2024\01.INPUT\Raw Data_New\441_South_Norwalk\PANOS)";*/
			std::string fullPath = directoryPathName.toStdString() + "\\" + ImageName.toStdString();
			std::ofstream outfile(pathFilename, std::ios::trunc);
			if (outfile.is_open())
			{
				ErrorFinding("INCREMENT 8");
				outfile << fullPath;
				outfile.close();
				ccLog::Print("New text file created and directory path written successfully.");
			}
			else
			{
				ccLog::Error("Failed to create or open the text file.");
				return;
			}
			//mat.initFromParameters(phi, theta, psi, T);
		}
		else
		{
			ccLog::Print("Image view is not true");
		}
	}
	else
	{
		ccLog::Error("currentView is empty or invalid.");
	}
}

void ccPointPropertiesDlg::activateDecrement()
{
	ccLog::Print("Entered into point activateDecrement method");
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = true;
	ImageZoom = true;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(true);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	if (Stored_polyline)
	{
		newtargetWin->removeFromOwnDB(Stored_polyline);
		delete Stored_polyline;
		Stored_polyline = nullptr;
	}

	ccLog::Print("Decrement the number");
	// Check if currentView is valid
	if (!currentView.isEmpty())
	{
		bool ok;
		int currentIntView = currentView.toInt(&ok);
		if (ok)
		{
			ErrorFinding(QString("DECREMENT 1 %1").arg(currentView));
			--currentIntView; // Increment the integer value
			currentView = QString::number(currentIntView); // Update currentView with the new value
			ccLog::Print(QString("Decrement currentView to: %1").arg(currentView));
		}
		else
		{
			ccLog::Error("currentView is not a valid integer.");
		}

		if (ImageZoom)
		{
			// Assuming `cloud` and `currentLabel` are valid and accessible
			ccLog::Print("Updating or creating the label at currentView");

			// Remove the old label if it exists
			if (currentLabel != nullptr)
			{
				m_associatedWin->removeFromOwnDB(currentLabel);

				delete currentLabel;
				currentLabel = nullptr;
			}

			if (reference_sphere1 != nullptr)
			{
				m_associatedWin->removeFromOwnDB(reference_sphere1);
				m_associatedWin->redraw();
				m_associatedWin->refresh();

				delete reference_sphere1;
				reference_sphere1 = nullptr;
			}

			if (reference_sphere2 != nullptr)
			{
				newtargetWin->removeFromOwnDB(reference_sphere2);
				newtargetWin->redraw();
				newtargetWin->refresh();

				delete reference_sphere2;
				reference_sphere2 = nullptr;
			}

			for (const QStringList& row : dataList)
			{
				if (row.size() >= 6 && row[0].trimmed() == currentView)
				{
					ImageName = row[1].trimmed();
					headingInRadians = row[6].toDouble();
					heading = row[6].toDouble();
					//if (heading > 180)
					//{
					//	heading -= 180; // Subtract 180 if the condition is false
					//}

					//heading -= 180;
					ErrorFinding("DECREMENT 2");
					ccLog::Print(QString("1st column value for current view %1: %2: %3").arg(currentView).arg(ImageName).arg(heading));
					break;
				}

				heading = qFloor(heading);
				XInRadians = -90.0;
				XInRadians = qFloor(XInRadians);
				ZInRadians = 0.0;
				ZInRadians = qFloor(ZInRadians);

				if (newtargetWin)
				{
					ccGLMatrixd mat = getMatrix();
					newtargetWin->signalEmitter()->blockSignals(true);
					newtargetWin->setBaseViewMat(mat);
					newtargetWin->signalEmitter()->blockSignals(false);
					newtargetWin->setFarClippingPlaneDepth(56);
					//newtargetWin->setNearClippingPlaneDepth(1.5);
					newtargetWin->setFov(100.0);
					newtargetWin->setPerspectiveState(true, true);

					newtargetWin->refresh();
					newtargetWin->redraw();
					//ErrorFinding("DECREMENT 3");
				}

				/*if (!m_associatedWin)
					return;

				ccGLMatrixd mat = getMatrix();
				m_associatedWin->signalEmitter()->blockSignals(true);
				m_associatedWin->setBaseViewMat(mat);
				m_associatedWin->signalEmitter()->blockSignals(false);
				m_associatedWin->setFarClippingPlaneDepth(56);
				m_associatedWin->setNearClippingPlaneDepth(1.5);
				m_associatedWin->setFov(80.0);
				m_associatedWin->setPerspectiveState(true, true);

				m_associatedWin->refresh();
				m_associatedWin->redraw();*/
			}

			unsigned int pointIndex = currentView.toUInt();
			ErrorFinding("DECREMENT 3");
			// Create the new label
			currentLabel = new cc2DLabel();
			currentLabel->addPickedPoint(pointCloud, pointIndex); // Use the incremented index
			currentLabel->setVisible(true);
			currentLabel->setName(QString::number(pointIndex));
			currentLabel->setDisplayedIn2D(false);
			currentLabel->displayPointLegend(true);
			//currentLabel->setRelativeMarkerScale(2.0);
			currentLabel->setCollapsed(true);

			// Add the new label to the display
			m_associatedWin->addToOwnDB(currentLabel);
			m_associatedWin->redraw();
			ErrorFinding("DECREMENT 4");
			ccLog::Print("Created or updated label at the new position.");

			// Retrieve the position of the label
			if (currentLabel->size() > 0)
			{
				const cc2DLabel::PickedPoint& pickedPoint = currentLabel->getPickedPoint(0);
				CCVector3 P = pickedPoint.getPointPosition();
				bool showAbsolute = true;
				CCVector3d Pd = (showAbsolute ? pickedPoint.cloudOrVertices()->toGlobal3d(P) : P);
				//currentLabel->setRelativeMarkerScale(3.0);

				m_selectedX = P.x;
				m_selectedY = P.y;
				m_selectedZ = P.z;

				// Print out the label's position for debugging
				ccLog::Print(QString("Label Position: (%1, %2, %3)")
					.arg(P.x, 0, 'f', 6)
					.arg(P.y, 0, 'f', 6)
					.arg(P.z, 0, 'f', 6));
			}
			else
			{
				ccLog::Error("Label does not have any picked points.");
			}
			onZoomButtonClicked();
			ErrorFinding("DECREMENT 5");
			exportPointsInsideBoundingBox(minCorner_1, maxCorner_1);
			ErrorFinding("DECREMENT 6");
			/*CCVector3d cameraPos = m_associatedWin->getViewportParameters().getCameraCenter();
			cameraPos.x = cameraPos.x - 3;
			cameraPos.y = cameraPos.y + 2;
			cameraPos.z = cameraPos.z + 6;
			m_associatedWin->setCameraPos(cameraPos);*/

			/*if (newtargetWin)
			{
				ccLog::Print("######################################");
				CCVector3d cameraPos = newtargetWin->getViewportParameters().getCameraCenter();
				cameraPos.x = cameraPos.x - 1;
				cameraPos.y = cameraPos.y - 1;
				cameraPos.z = cameraPos.z + 8;
				newtargetWin->setCameraPos(cameraPos);

			}*/

			//if (newtargetWin)
			//{
			//	ccLog::Print("######################################");

			//	//const ccViewportParameters& params = newtargetWin->getViewportParameters();
			//	//CCVector3d cameraPos = params.getCameraCenter();
			//	/*ccLog::Print(QString("Camera Position Before Update in increment: (%1, %2, %3)")
			//		.arg(cameraPos.x)
			//		.arg(cameraPos.y)
			//		.arg(cameraPos.z));*/

			//	// Modify the camera position
			//	cameraPos.x -= 1;
			//	cameraPos.y -= 1;
			//	cameraPos.z += 8;

			//	// Log the new camera position
			//	ccLog::Print(QString("Camera Position After Update: (%1, %2, %3)")
			//		.arg(cameraPos.x)
			//		.arg(cameraPos.y)
			//		.arg(cameraPos.z));

			//	newtargetWin->signalEmitter()->blockSignals(true);
			//	newtargetWin->setCameraPos(cameraPos);
			//	newtargetWin->signalEmitter()->blockSignals(false);

			//	newtargetWin->redraw();

			//	//m_associatedWin->signalEmitter()->blockSignals(true);
			//	//m_associatedWin->setCameraPos(CCVector3d(m_ui->exDoubleSpinBox->value(),
			//	//	m_ui->eyDoubleSpinBox->value(),
			//	//	m_ui->ezDoubleSpinBox->value()));
			//	//m_associatedWin->signalEmitter()->blockSignals(false);

			//	//m_associatedWin->redraw();
			//}

			onZoomClicked();
			ErrorFinding("DECREMENT 7");
			std::string pathFilename = "C:\\Temp\\Panorama.txt";
			/*std::string directoryPath = R"(\\10.15.1.22\Video 2\Teleqo_Tech\Project-32_NORWALK_2024\01.INPUT\Raw Data_New\441_South_Norwalk\PANOS)";*/
			std::string fullPath = directoryPathName.toStdString() + "\\" + ImageName.toStdString();
			std::ofstream outfile(pathFilename, std::ios::trunc);
			if (outfile.is_open())
			{
				ErrorFinding("DECREMENT 8");
				outfile << fullPath;
				outfile.close();
				ccLog::Print("New text file created and directory path written successfully.");
			}
			else
			{
				ccLog::Error("Failed to create or open the text file.");
				return;
			}
		}
		else
		{
			ccLog::Print("Image view is not true");
		}
	}
	else
	{
		ccLog::Error("currentView is empty or invalid.");
	}
}

ccGLMatrixd ccPointPropertiesDlg::getMatrix()
{
	const double phi = CCCoreLib::DegreesToRadians(ZInRadians);
	const double psi = CCCoreLib::DegreesToRadians(XInRadians);
	const double theta = CCCoreLib::DegreesToRadians(heading);

	ccGLMatrixd mat;
	CCVector3d T(0, 0, 0);
	mat.initFromParameters(phi, theta, psi, T);

	return mat;
}

void ccPointPropertiesDlg::AddNewSphere()
{
	ErrorFinding("point properties 1");
	ccLog::Print("Entered into point AddNewSphere method");

	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = true;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating -------------------");

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;

	pointPropertiesButton->setDown(false);
	pointPointDistanceButton->setDown(false);
	/*pointsAngleButton->setDown(false);
	rectZoneToolButton->setDown(false);*/

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(true);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);
	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::Movesphere()
{
	ccLog::Print("entered into move sphere");

	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = true;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating -------------------");

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;

	pointPropertiesButton->setDown(false);
	pointPointDistanceButton->setDown(false);
	/*pointsAngleButton->setDown(false);
	rectZoneToolButton->setDown(false);*/

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(true);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);
	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::DeleteSelectedSphere()
{
	ErrorFinding("point properties DeleteSelectedSphere");
	ccLog::Print("Entered intoDeleteSelectedSphere method");
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = true;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	ccLog::Print("activating the DeleteSelectedSphere");

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(false);

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);

	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);

}

void ccPointPropertiesDlg::activateGoogleMap()
{
	ErrorFinding("point properties activateGoogleMap");
	ccLog::Print("Entered into activateGoogleMap method");
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = true;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	pointPropertiesButton->setDown(false);


	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(true);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);

	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);

	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activatePointPropertiesDisplay()
{
	ErrorFinding("point properties 1");
	ccLog::Print("Entered into point properties method");
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = true;
	reference_information = true;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	if (m_associatedWin)
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);

	m_pickingMode = POINT_INFO;
	pointPropertiesButton->setDown(true);
	pointPointDistanceButton->setDown(false);
	/*pointsAngleButton->setDown(false);
	rectZoneToolButton->setDown(false);*/

	VL_Vertical_reflector->setDown(false);
	MS_Milestones->setDown(false);
	AC_Access->setDown(false);
	EP_Extra_paved_area->setDown(false);
	DS_Downspout->setDown(false);
	HP_Horizontal_reflector_point->setDown(false);
	LT_Lighting->setDown(false);
	IS_Intersections->setDown(false);
	VS_Vertical_Signs->setDown(false);
	LK_Links->setDown(false);
	OP_Overpass->setDown(false);
	RC_Railway_crossing->setDown(false);
	RD_Roundabout->setDown(false);
	RP_Road_marking_point->setDown(false);
	SS_Sign_support->setDown(false);
	TC_Traffic_calming_elements->setDown(false);
	TL_Traffic_lights->setDown(false);
	VM_Variable_message_panel->setDown(false);

	SnapPoint->setDown(false);
	polygon_point->setDown(false);
	GoogleMap_Button->setDown(false);

	Image_button->setDown(false);
	Increment_button->setDown(false);
	decrement_button->setDown(false);

	pointPointDistanceButton->setDown(false);
	OpenFileButton->setDown(false);
	SaveCsvButton->setDown(false);
	deletePoint->setDown(false);
	m_label->setVisible(false);
	m_rect2DLabel->setVisible(false);
}

void ccPointPropertiesDlg::activateDistanceDisplay()
{
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = false;

	m_pickingMode = POINT_POINT_DISTANCE;
	pointPropertiesButton->setDown(false);
	pointPointDistanceButton->setDown(true);
	/*pointsAngleButton->setDown(false);
	rectZoneToolButton->setDown(false);*/
	m_label->setVisible(true);
	m_rect2DLabel->setVisible(false);

	if (m_associatedWin)
	{
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);
		m_associatedWin->redraw(false);
	}
}

void ccPointPropertiesDlg::activateAngleDisplay()
{
	m_pickingMode = POINTS_ANGLE;
	pointPropertiesButton->setDown(false);
	pointPointDistanceButton->setDown(false);
	/*pointsAngleButton->setDown(true);
	rectZoneToolButton->setDown(false);*/
	m_label->setVisible(true);
	m_rect2DLabel->setVisible(false);

	if (m_associatedWin)
	{
		m_associatedWin->setInteractionMode(ccGLWindowInterface::MODE_TRANSFORM_CAMERA);
		m_associatedWin->redraw(false);
	}
}

void ccPointPropertiesDlg::activate2DZonePicking()
{
	m_pickingMode = RECT_ZONE;
	pointPropertiesButton->setDown(false);
	pointPointDistanceButton->setDown(false);
	/*pointsAngleButton->setDown(false);
	rectZoneToolButton->setDown(true);*/
	m_label->setVisible(false);
	//m_rect2DLabel->setVisible(false);

	if (m_associatedWin)
	{
		m_associatedWin->setInteractionMode(ccGLWindowInterface::INTERACT_SEND_ALL_SIGNALS);
		m_associatedWin->redraw(false);
	}
}

void ccPointPropertiesDlg::initializeState()
{
	assert(m_label && m_rect2DLabel);
	m_label->clear();
	m_rect2DLabel->setVisible(false);	//=invalid
	m_rect2DLabel->setSelected(true);	//=closed

	if (m_associatedWin)
		m_associatedWin->redraw(false);
}

void ccPointPropertiesDlg::exportCurrentLabel()
{
	ccHObject* labelObject = nullptr;
	if (m_pickingMode == RECT_ZONE)
		labelObject = (m_rect2DLabel->isSelected() && m_rect2DLabel->isVisible() ? m_rect2DLabel : nullptr);
	else
		labelObject = (m_label && m_label->size() > 0 ? m_label : nullptr);
	
	if (!labelObject)
	{
		return;
	}

	//detach current label from window
	if (m_associatedWin)
		m_associatedWin->removeFromOwnDB(labelObject);
	labelObject->setSelected(false);

	ccHObject* newLabelObject = nullptr;
	if (m_pickingMode == RECT_ZONE)
	{
		//if (m_associatedWin)
		//	m_rect2DLabel->setParameters(m_associatedWin->getViewportParameters());
		newLabelObject = m_rect2DLabel = new cc2DViewportLabel();
		m_rect2DLabel->setVisible(false);	//=invalid
		m_rect2DLabel->setSelected(true);	//=closed
	}
	else
	{
		//attach old label to first point cloud by default
		m_label->getPickedPoint(0).entity()->addChild(labelObject);
		newLabelObject = m_label = new cc2DLabel();
		m_label->setSelected(true);
	}

	Q_EMIT newLabel(labelObject);

	if (m_associatedWin)
	{
		m_associatedWin->addToOwnDB(newLabelObject);
		m_associatedWin->redraw(true, false);
	}	
}

void ccPointPropertiesDlg::processPickedPoint(const PickedItem& picked)
{
	assert(picked.entity);
	assert(m_label);
	assert(m_associatedWin);

	switch (m_pickingMode)
	{
	case POINT_INFO:
		m_label->clear();
		break;
	case POINT_POINT_DISTANCE:
		if (m_label->size() >= 2)
			m_label->clear();
		break;
	case POINTS_ANGLE:
		if (m_label->size() >= 3)
			m_label->clear();
		break;
	case RECT_ZONE:
		return; //we don't use this slot for 2D mode
	}

	if (picked.entity->isKindOf(CC_TYPES::POINT_CLOUD))
	{
		m_label->addPickedPoint(static_cast<ccGenericPointCloud*>(picked.entity), picked.itemIndex, picked.entityCenter);
	}
	else if (picked.entity->isKindOf(CC_TYPES::MESH))
	{
		m_label->addPickedPoint(static_cast<ccGenericMesh*>(picked.entity), picked.itemIndex, CCVector2d(picked.uvw.x, picked.uvw.y), picked.entityCenter);
	}
	else
	{
		assert(false);
		return;
	}
	
	m_label->setVisible(true);
	m_label->displayPointLegend(m_label->size() == 3); //we need to display 'A', 'B' and 'C' for 3-points labels
	if (m_label->size() == 1 && m_associatedWin)
	{
		m_label->setPosition(static_cast<float>(picked.clickPoint.x() + 20) / m_associatedWin->glWidth(), static_cast<float>(picked.clickPoint.y() + 20) / m_associatedWin->glHeight());
	}

	//output info to Console
	QStringList body = m_label->getLabelContent(ccGui::Parameters().displayedNumPrecision);
	ccLog::Print(QString("[Picked] ") + m_label->getName());
	for (QString& row : body)
	{
		ccLog::Print(QString("[Picked]\t- ") + row);
	}

	if (m_associatedWin)
	{
		m_associatedWin->redraw();
	}
}


void ccPointPropertiesDlg::processClickedPoint(int x, int y)
{
	if (m_pickingMode != RECT_ZONE)
	{
		return;
	}

	if (!m_rect2DLabel || !m_associatedWin)
	{
		assert(false);
		return;
	}

	QPointF pos2D = m_associatedWin->toCenteredGLCoordinates(x, y);

	if (m_rect2DLabel->isSelected()) //already closed? we start a new label
	{
		cc2DViewportLabel::ROI roi{	static_cast<float>(pos2D.x()),
									static_cast<float>(pos2D.y()),
									0.0f,
									0.0f};

		if (m_associatedWin)
		{
			m_rect2DLabel->setParameters(m_associatedWin->getViewportParameters());
		}
		m_rect2DLabel->setVisible(false);	//=invalid
		m_rect2DLabel->setSelected(false);	//=not closed
		m_rect2DLabel->setRoi(roi);
		m_rect2DLabel->setName(QString()); //reset name before display!
	}
	else //we close the existing one
	{
		cc2DViewportLabel::ROI roi {m_rect2DLabel->roi()[0],
									m_rect2DLabel->roi()[1],
									static_cast<float>(pos2D.x()),
									static_cast<float>(pos2D.y()) };
		m_rect2DLabel->setRoi(roi);
		m_rect2DLabel->setVisible(true);	//=valid
		m_rect2DLabel->setSelected(true);	//=closed
	}

	if (m_associatedWin)
	{
		m_associatedWin->redraw(true, false);
	}
}

void ccPointPropertiesDlg::update2DZone(int x, int y, Qt::MouseButtons buttons)
{
	if (m_pickingMode != RECT_ZONE)
	{
		return;
	}

	if (m_rect2DLabel->isSelected())
	{
		return;
	}

	if (!m_associatedWin)
	{
		assert(false);
		return;
	}

	QPointF pos2D = m_associatedWin->toCenteredGLCoordinates(x, y);

	cc2DViewportLabel::ROI roi {m_rect2DLabel->roi()[0],
								m_rect2DLabel->roi()[1],
								static_cast<float>(pos2D.x()),
								static_cast<float>(pos2D.y()) };
	m_rect2DLabel->setRoi(roi);
	m_rect2DLabel->setVisible(true);

	m_associatedWin->redraw(true, false);
}

static QString s_last2DLabelComment;

void ccPointPropertiesDlg::close2DZone()
{
	if (m_pickingMode != RECT_ZONE)
		return;

	if (m_rect2DLabel->isSelected() || !m_rect2DLabel->isVisible())
		return;

	m_rect2DLabel->setSelected(true);

	bool ok;
	QString title = QInputDialog::getText(this, "Set area label title", "Title:", QLineEdit::Normal, s_last2DLabelComment, &ok);
	if (!ok)
	{
		m_rect2DLabel->setVisible(false);
	}
	else
	{
		m_rect2DLabel->setName(title);
		s_last2DLabelComment = title;
	}

	if (m_associatedWin)
		m_associatedWin->redraw(true, false);
}

void ccPointPropertiesDlg::activateSaveCsvButton()
{
	
}

void ccPointPropertiesDlg::Z_Value_Validation()
{
	ErrorFinding("point properties Z_Value_Validation");
	ccLog::Print("Entered into Z_Value_Validation method");
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = false;
	Z_value = true;

	ccLog::Print("trigger the Z_Value replacement");
}

void ccPointPropertiesDlg::SearchLine()
{
	ErrorFinding("point properties SearchLine");
	ccLog::Print("Entered into SearchLine method");
	bVertical_reflector = false;
	bMilestones = false;
	bAccess = false;
	bExtra_paved_area = false;
	bDownspout = false;
	bHorizontal_reflector_point = false;
	bVertical_Signs = false;
	bIntersections = false;
	bLighting = false;
	bLinks = false;
	bOverpass = false;
	bRailway_crossing = false;
	bRoundabout = false;
	bRoad_marking_point = false;
	bSign_support = false;
	bTraffic_calming_elements = false;
	bTraffic_lights = false;
	bVariable_message_panel = false;

	DeleteSphere = false;
	reference_point = false;
	reference_information = false;
	csvReading = false;
	Increment = false;
	Decrement = false;
	ImageZoom = false;
	GoogleMap = false;
	AssertCount = false;
	moveSphere = false;
	addNewSphere = false;
	move = false;
	addNew = false;
	grid_view = true;
	Z_value = false;

	ccLog::Print("trigger the grid view");
	if (reference_sphere1 != nullptr)
	{
		m_associatedWin->removeFromOwnDB(reference_sphere1);
		m_associatedWin->redraw();
		m_associatedWin->refresh();

		delete reference_sphere1;
		reference_sphere1 = nullptr;
	}

	if (reference_sphere2 != nullptr)
	{
		newtargetWin->removeFromOwnDB(reference_sphere2);
		newtargetWin->redraw();
		newtargetWin->refresh();

		delete reference_sphere2;
		reference_sphere2 = nullptr;
	}

	QDialog TabelView;
	Ui::TabelView TabelViewUi{};
	TabelViewUi.setupUi(&TabelView);

	QObject::connect(TabelViewUi.okbutton, &QPushButton::clicked, [=, &TabelView]()
		{
			QString TextValue = TabelViewUi.lineEdit->text().trimmed(); // Remove extra spaces
			QStringList parts = TextValue.split(',');

			if (!cloudpoint1)
			{
				ccLog::Warning("The point cloud is null.");
				TabelView.reject();
				return;
			}

			double x = 0.0, y = 0.0, z = 0.0;

			if (parts.size() == 3)
			{
				bool okX, okY, okZ;
				x = parts[0].toDouble(&okX);
				y = parts[1].toDouble(&okY);
				z = parts[2].toDouble(&okZ);

				if (!(okX && okY && okZ))
				{
					ccLog::Warning("Invalid coordinate values.");
					TabelView.reject();
					return;
				}
			}

			m_selectedX = x + scaleX;
			m_selectedY = y + scaleY;
			m_selectedZ = z + scaleZ;

			CCVector3 selectedPoint(static_cast<PointCoordinateType>(m_selectedX),
				static_cast<PointCoordinateType>(m_selectedY),
				static_cast<PointCoordinateType>(m_selectedZ));

			if (newtargetWin->getUniqueID() == 3)
			{
				ccLog::Print(QString("unique id %1").arg(newtargetWin->getWindowTitle()));

				PointCoordinateType sphereRadius = 0.2;
				CCVector3 spherePos = selectedPoint;

				ccGLMatrix trans;
				trans.setTranslation(spherePos);
				QString sphereName = QString("reference");
				reference_sphere2 = new ccSphere(sphereRadius, &trans, sphereName);
				reference_sphere2->showNameIn3D(true);
				reference_sphere2->setTempColor(ccColor::Rgb(255, 149, 149), true);

				newtargetWin->addToOwnDB(reference_sphere2);
				newtargetWin->redraw();
			}

			if (m_associatedWin->getUniqueID() == 1)
			{
				ccLog::Print(QString("unique id %1").arg(m_associatedWin->getWindowTitle()));

				PointCoordinateType sphereRadius = 0.2;
				CCVector3 spherePos = selectedPoint;

				ccGLMatrix trans;
				trans.setTranslation(spherePos);
				QString sphereName = QString("reference");
				reference_sphere1 = new ccSphere(sphereRadius, &trans, sphereName);
				reference_sphere1->showNameIn3D(true);
				reference_sphere1->setTempColor(ccColor::Rgb(255, 149, 149), true);

				m_associatedWin->addToOwnDB(reference_sphere1);
				m_associatedWin->redraw();
			}

			onZoomClicked();
			onReferenceZoomClicked();
			TabelView.accept();
		});

	TabelView.exec();
	ccLog::Print("completed----");
	
}

void ccPointPropertiesDlg::reference_sphere()
{
	ccLog::Print("[INFO] Reference point to the sphere activated");

	// Open a file dialog to select a CSV file
	QString filePath = QFileDialog::getOpenFileName(
		this,
		tr("Open CSV File"),
		QString(),
		tr("CSV Files (*.csv);;All Files (*)")
	);

	if (filePath.isEmpty())
	{
		ccLog::Print("[WARNING] No file selected.");
		QMessageBox::warning(this, tr("No File Selected"), tr("You did not select a file."));
		return;
	}

	std::string filename = filePath.toStdString();
	std::ifstream file(filename);
	if (!file.is_open())
	{
		ccLog::Print(QString("[ERROR] Failed to open file: %1").arg(filePath).toStdString().c_str());
		QMessageBox::critical(this, tr("File Error"), tr("Failed to open file: %1").arg(filePath));
		return;
	}

	QString CSvfileName;
	ccColor::Rgb sphereColor;
	bool isVerticalSigns = false;
	if (filename.find("VL_Vertical_reflector") != std::string::npos)
	{
		CSvfileName = "VL_Vertical_reflector";
		sphereColor = ccColor::Rgb(0, 0, 255);
	}
	else if (filename.find("MS_Milestones") != std::string::npos)
	{
		CSvfileName = "MS_Milestones";
		sphereColor = ccColor::Rgb(255, 127, 0);
	}
	else if (filename.find("AC_Access") != std::string::npos)
	{
		CSvfileName = "AC_Access";
		sphereColor = ccColor::Rgb(255, 255, 0);
	}
	else if (filename.find("EP_Extra_paved_area") != std::string::npos)
	{
		CSvfileName = "EP_Extra_paved_area";
		sphereColor = ccColor::Rgb(255, 204, 153);
	}
	else if (filename.find("DS_Downspout") != std::string::npos)
	{
		CSvfileName = "DS_Downspout";
		sphereColor = ccColor::Rgb(255, 0, 0);
	}
	else if (filename.find("HP_Horizontal_reflector_point") != std::string::npos)
	{
		CSvfileName = "HP_Horizontal_reflector_point";
		sphereColor = ccColor::Rgb(0, 255, 255);
	}
	else if (filename.find("VS_Vertical_Signs") != std::string::npos)
	{
		CSvfileName = "VS_Vertical_Signs";
		sphereColor = ccColor::Rgb(255, 255, 255);
		isVerticalSigns = true;
	}
	else if (filename.find("IS_Intersections") != std::string::npos)
	{
		CSvfileName = "IS_Intersections";
		sphereColor = ccColor::Rgb(255, 0, 255);
	}
	else if (filename.find("LG_Traffic_lighting") != std::string::npos)
	{
		CSvfileName = "LG_Traffic_lighting";
		sphereColor = ccColor::Rgb(127, 127, 127);
	}
	else if (filename.find("LK_Links") != std::string::npos)
	{
		CSvfileName = "LK_Links";
		sphereColor = ccColor::Rgb(255, 187, 252);
	}
	else if (filename.find("OP_Overpass") != std::string::npos)
	{
		CSvfileName = "OP_Overpass";
		sphereColor = ccColor::Rgb(255, 0, 127);
	}
	else if (filename.find("RC_Railway_crossing") != std::string::npos)
	{
		CSvfileName = "RC_Railway_crossing";
		sphereColor = ccColor::Rgb(153, 153, 0);
	}
	else if (filename.find("RD_Roundabout") != std::string::npos)
	{
		CSvfileName = "RD_Roundabout";
		sphereColor = ccColor::Rgb(170, 0, 255);
	}
	else if (filename.find("RP_Road_marking_point") != std::string::npos)
	{
		CSvfileName = "RP_Road_marking_point";
		sphereColor = ccColor::Rgb(255, 85, 127);
	}
	else if (filename.find("SS_Sign_support") != std::string::npos)
	{
		CSvfileName = "SS_Sign_support";
		sphereColor = ccColor::Rgb(173, 115, 173);
	}
	else if (filename.find("TC_Traffic_calming_elements") != std::string::npos)
	{
		CSvfileName = "TC_Traffic_calming_elements";
		sphereColor = ccColor::Rgb(170, 255, 0);
	}
	else if (filename.find("TL_Traffic_lights") != std::string::npos)
	{
		CSvfileName = "TL_Traffic_lights";
		sphereColor = ccColor::Rgb(255, 190, 127);
	}
	else if (filename.find("VM_Variable_message_panel") != std::string::npos)
	{
		CSvfileName = "VM_Variable_message_panel";
		sphereColor = ccColor::Rgb(150, 220, 255);
	}

	std::vector<std::tuple<double, double, double>> coordinates;
	std::vector<ccColor::Rgb> colorList;

	std::string line;
	int lineNumber = 0;

	while (std::getline(file, line))
	{
		++lineNumber;
		std::stringstream ss(line);
		std::vector<std::string> cells;
		std::string cell;

		// Split by semicolon
		while (std::getline(ss, cell, ';'))
		{
			cells.push_back(QString::fromStdString(cell).trimmed().toStdString());
		}

		if (cells.empty())
			continue;

		std::string lastColumn = cells.back();

		// Split last column by comma
		std::stringstream coordStream(lastColumn);
		std::string coordPart;
		std::vector<std::string> xyz;

		while (std::getline(coordStream, coordPart, ','))
		{
			xyz.push_back(QString::fromStdString(coordPart).trimmed().toStdString());
		}

		if (xyz.size() != 3)
		{
			ccLog::Print(QString("[WARNING] Invalid coordinate triplet at line %1: %2")
				.arg(lineNumber)
				.arg(QString::fromStdString(lastColumn)));
			continue;
		}

		try
		{
			double x = std::stod(xyz[0]);
			double y = std::stod(xyz[1]);
			double z = std::stod(xyz[2]);
			coordinates.emplace_back(x, y, z);

			ccLog::Print(QString("cell size %1").arg(cells.size()));
			ccLog::Print(QString("[DEBUG] Cell[2] content: '%1'").arg(QString::fromStdString(cells[2])));


			if (isVerticalSigns && cells.size() > 2 && !QString::fromStdString(cells[2]).trimmed().isEmpty())
			{
				colorList.push_back(ccColor::Rgb(0, 255, 0));
			}
			else
			{
				ccLog::Print("The 3rd column is empty or not a vertical sign");
				colorList.push_back(sphereColor);
			}
		}
		catch (const std::exception& e)
		{
			ccLog::Print(QString("[ERROR] Failed to parse coordinates at line %1: %2")
				.arg(lineNumber)
				.arg(e.what()));
		}
	}

	file.close();
	ccLog::Print(QString("[INFO] Successfully loaded %1 points from CSV").arg(coordinates.size()).toStdString().c_str());

	//CCVector3d globalShift(-434690.00, -4586280.00, 0); // Adjust the z shift if necessary

	CCVector3d globalShift(scaleX, scaleY, scaleZ);

	// Create point Cloud_reference
	Cloud_reference = new ccPointCloud();
	Cloud_reference->setName(CSvfileName);
	Cloud_reference->setGlobalShift(globalShift);

	if (!Cloud_reference->reserve(static_cast<unsigned>(coordinates.size())))
	{
		ccLog::Print("[ERROR] Failed to reserve memory for point Cloud_reference.");
		delete Cloud_reference;
		return;
	}
	Cloud_reference->showColors(true);

	for (const auto& coord : coordinates)
	{
		double x, y, z;
		std::tie(x, y, z) = coord;

		CCVector3 shiftedCoord(x + scaleX, y + scaleY, z + scaleZ);

		Cloud_reference->addPoint(shiftedCoord);
	}

	if (!Cloud_reference->reserveTheRGBTable())
	{
		ccLog::Print("[ERROR] Failed to reserve RGB table.");
		delete Cloud_reference;
		return;
	}

	for (unsigned i = 0; i < Cloud_reference->size(); ++i)
	{
		Cloud_reference->addColor(colorList[i]);
	}

	Cloud_reference->setPointSize(14);

	if (Cloud_reference->size() == 0)
	{
		ccLog::Print("[WARNING] Point Cloud_reference is empty. No points were added.");
		delete Cloud_reference;
		return;
	}

	MainWindow::TheInstance()->addToDB(Cloud_reference);
	m_associatedWin->addToOwnDB(Cloud_reference, false);
	Original_cloud_data = Cloud_reference;
	Reference_Original_cloud_data = Cloud_reference;
	ccLog::Print("[INFO] Point Cloud_reference created and added to DB successfully.");

	ccLog::Print(QString("[DEBUG] Original_Cloud_reference_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
	ccLog::Print(QString("[DEBUG] Reference_Original_Cloud_reference_data is %1").arg(Reference_Original_cloud_data ? "VALID" : "NULL"));

	ccLog::Print(QString("[**] Original_Cloud_reference_data size %1").arg(Original_cloud_data->size()));
	ccLog::Print(QString("[$$] Reference_Original_Cloud_reference_data size %1").arg(Reference_Original_cloud_data->size()));

	if (m_associatedWin)
	{
		m_associatedWin->redraw();
		m_associatedWin->refresh();
	}

	ccLog::Print("=== m_associatedWin DB Tree ===");
	for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
	{
		ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
		ccLog::Print(QString("Found in m_associatedWin: %1").arg(child->getName()));
	}

}

void ccPointPropertiesDlg::Create_csv_path()
{
	ccLog::Print("Load the CSV");

	QDialog Csv_Load;
	Ui::Csv_Load Csv_LoadUi{};
	Csv_LoadUi.setupUi(&Csv_Load);

	connect(Csv_LoadUi.BrowseBtn, &QToolButton::clicked, &Csv_Load, [&]() {
		QString folderPath = QFileDialog::getExistingDirectory(nullptr, "Select Folder", "");

		if (!folderPath.isEmpty())
		{
			Csv_LoadUi.CSVTextbx->setText(folderPath);
		}
		});
	connect(Csv_LoadUi.OK_btn, &QPushButton::clicked, &Csv_Load, [&]() {
		selected_Path = Csv_LoadUi.CSVTextbx->text();

		if (selected_Path.isEmpty()) {
			ccLog::Error("No folder selected.");
			return;
		}

		Csv_Load.accept();
		});

	if (Csv_Load.exec() == QDialog::Accepted)
	{
		ccLog::Print(QString("Selected folder path: %1").arg(selected_Path));
	}
}

void ccPointPropertiesDlg::onShortcutTriggered(int key)
{
	ccLog::Print(QString("[INFO] Shortcut Triggered: Key %1").arg(key));

	switch (key)
	{
	case Qt::Key_I:
		activateIS_Intersections();
		return;

	case Qt::Key_E:
		activateEP_Extra_paved_area();
		return;

	case Qt::Key_J:
		activateVM_Variable_message_panel();
		return;

	case Qt::Key_V:
		activateVS_Vertical_Signs();
		return;

	case Qt::Key_T:
		activatePolygon();
		return;

	case Qt::Key_W:
		activateVL_Vertical_reflector();
		return;

	case Qt::Key_L:
		activateLT_Lighting();
		return;

	case Qt::Key_R:
		AddNewSphere();
		return;

	case Qt::Key_D:
		activateDS_Downspout();
		return;

	case Qt::Key_F:
		activateIncrement();
		return;

	case Qt::Key_G:
		activateDecrement();
		return;

	case Qt::Key_H:
		activateImageZoom();
		return;

	case Qt::Key_A:
		activateAC_Access();
		return;

	case Qt::Key_B:
		activateTL_Traffic_lights();
		return;

	case Qt::Key_K:
		activateLK_Links();
		return;

	case Qt::Key_M:
		activateGoogleMap();
		return;

	case Qt::Key_U:
		activatePointPropertiesDisplay();
		return;

	case Qt::Key_X:
		activateHP_Horizontal_reflector_point();
		return;

	case Qt::Key_O:
		activateOP_Overpass();
		return;

	case Qt::Key_C:
		activateRC_Railway_crossing();
		return;

	case Qt::Key_N:
		activateRD_Roundabout();
		return;

	case Qt::Key_S:
		activateSS_Sign_support();
		return;

	case Qt::Key_P:
		activateRP_Road_marking_point();
		return;

	case Qt::Key_Q:
		activateTC_Traffic_calming_elements();
		return;

	case Qt::Key_Y:
		activateMS_Milestones();
		return;
	

	default:
		//nothing to do
		break;
	}
}
