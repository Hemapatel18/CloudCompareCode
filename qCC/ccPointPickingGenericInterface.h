//##########################################################################[15:34:27] I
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

#ifndef CC_POINT_PICKING_GENERIC_INTERFACE_HEADER
#define CC_POINT_PICKING_GENERIC_INTERFACE_HEADER

//Local
#include "ccOverlayDialog.h"
#include "ccCommon.h"
#include "ccPickingListener.h"
#include <ccHObject.h>
#include "ccPickingListener.h"
#include <QDialog>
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
#include "ui_Assert.h"
#include "ui_z_value_evaluation.h"


//CCCoreLib
#include <CCGeom.h>
#include <QObject>

//system
#include <vector>
#include <MainWindow.h>
#include <ccGuiParameters.h>

#include <QDialog>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QStringList>
#include <QDebug>
#include <ccGLWindow.h>
#include "ccPolyline.h"
#include <ccBox.h>

class ccGLWindowInterface;
class ccPointCloud;
class ccHObject;
class ccPickingHub;

/** Generic interface for any dialog/graphical interactor that relies on point picking.
**/
class ccPointPickingGenericInterface : public ccOverlayDialog, public ccPickingListener
{
	Q_OBJECT

public:

	//! Default constructor
	explicit ccPointPickingGenericInterface(ccPickingHub* pickingHub, QWidget* parent = nullptr);
	//! Destructor
	~ccPointPickingGenericInterface() override = default;

	//inherited from ccOverlayDialog
	bool linkWith(ccGLWindowInterface* win) override;
	bool start() override;
	void stop(bool state) override;

	//! Inherited from ccPickingListener
	void onItemPicked(const PickedItem& pi) override;


	void onZoomClicked();
	void zoomBox(const CCVector3& minCorner, const CCVector3& maxCorner);
	void zoomToBoundingBox(const CCVector3& minCorner, const CCVector3& maxCorner);
	void onZoomButtonClicked();

	void exportPointsInsideBoundingBox(const CCVector3& minCorner, const CCVector3& maxCorner);
	bool validateSceneDatabase();

	void CreateSpherefromSavedCsvFile();

	void compareSphereWithCSV(const QString& fileName, const QString& X, const QString& Y, const QString& Z);
	void compareNewSphereWithCSV(const QString& fileName, const QString& X, const QString& Y, const QString& Z, const QString& E, const QString& F, const QString& G, int m_clickedPointIndex);
	void addPointToTempCloud(ccPointCloud* cloud, ccColor::Rgb newColor, double x, double y, double z);
	void addPointToOriginalCloud(ccPointCloud* cloud, ccColor::Rgb newColor, double x, double y, double z);

	void compareSphereWithCSVAndUpdateZ_Value(const QString& fileName, const QString& X, const QString& Y, const QString& Z, const QString& Updated_Z_Value);

	void ErrorFinding(const QString& message);
	int countRowsInCSV(const QString& filename, Ui::Assert_Count* Assert_Count, bool bLighting, bool bTrafficSign, bool bVerticalSign) const;

	void Distance();

	ccSphere* mDraggingSphere = nullptr; // Pointer to the sphere being dragged
	QPointF mDragStartPosition;          // Initial mouse position when dragging starts
	CCVector3 mSphereStartPosition;      // Initial position of the sphere

	void openMatchDialogAC_Access(const QStringList& matchedFields);
	void openMatchDialogEP_Extra_paved_area(const QStringList& matchedFields);
	void openMatchDialogDS_Downspout(const QStringList& matchedFields);
	void openMatchDialogHP_Horizontal_reflector_point(const QStringList& matchedFields);
	void openMatchDialogVS_Vertical_Signs(const QStringList& matchedFields);
	void openMatchDialogIS_Intersections(const QStringList& matchedFields);
	void openMatchDialogLT_Lighting(const QStringList& matchedFields);
	void openMatchDialogLK_Links(const QStringList& matchedFields);
	void openMatchDialogOP_Overpass(const QStringList& matchedFields);
	void openMatchDialogRC_Railway_crossing(const QStringList& matchedFields);
	void openMatchDialogRD_Roundabout(const QStringList& matchedFields);
	void openMatchDialogRP_Road_marking_point(const QStringList& matchedFields);
	void openMatchDialogSS_Sign_support(const QStringList& matchedFields);
	void openMatchDialogTC_Traffic_calming_elements(const QStringList& matchedFields);
	void openMatchDialogTL_Traffic_lights(const QStringList& matchedFields);
	void openMatchDialogVM_Variable_message_panel(const QStringList& matchedFields);
	void openMatchDialogVL_Vertical_reflector(const QStringList& matchedFields);
	void openMatchDialogMS_Milestones(const QStringList& matchedFields);




	void updateCSVFromDialogAC_Access(const QString& fileName, const Ui::AC_Access& ui, const QStringList& matchedFields);
	void updateCSVFromDialogEP_Extra_paved_area(const QString& fileName, const Ui::EP_Extra_paved_area& ui, const QStringList& matchedFields);
	void updateCSVFromDialogDS_Downspout(const QString& fileName, const Ui::DS_Downspout& ui, const QStringList& matchedFields);
	void updateCSVFromDialogHP_Horizontal_reflector_point(const QString& fileName, const Ui::HP_Horizontal_reflector_point& ui, const QStringList& matchedFields);
	void updateCSVFromDialogVS_Vertical_Signs(const QString& fileName, const Ui::VS_Vertical_Signs& ui, const QStringList& matchedFields);
	void updateCSVFromDialogIS_Intersections(const QString& fileName, const Ui::IS_Intersections& ui, const QStringList& matchedFields);
	void updateCSVFromDialogLT_Lighting(const QString& fileName, const Ui::LT_Lighting& ui, const QStringList& matchedFields);
	void updateCSVFromDialogLK_Links(const QString& fileName, const Ui::LK_Links& ui, const QStringList& matchedFields);
	void updateCSVFromDialogOP_Overpass(const QString& fileName, const Ui::OP_Overpass& ui, const QStringList& matchedFields);
	void updateCSVFromDialogRC_Railway_crossing(const QString& fileName, const Ui::RC_Railway_crossing& ui, const QStringList& matchedFields);
	void updateCSVFromDialogRD_Roundabout(const QString& fileName, const Ui::RD_Roundabout& ui, const QStringList& matchedFields);
	void updateCSVFromDialogRP_Road_marking_point(const QString& fileName, const Ui::RP_Road_marking_point& ui, const QStringList& matchedFields);
	void updateCSVFromDialogSS_Sign_support(const QString& fileName, const Ui::SS_Sign_support& ui, const QStringList& matchedFields);
	void updateCSVFromDialogTC_Traffic_calming_elements(const QString& fileName, const Ui::TC_Traffic_calming_elements& ui, const QStringList& matchedFields);
	void updateCSVFromDialogTL_Traffic_lights(const QString& fileName, const Ui::TL_Traffic_lights& ui, const QStringList& matchedFields);
	void updateCSVFromDialogVM_Variable_message_panel(const QString& fileName, const Ui::VM_Variable_message_panel& ui, const QStringList& matchedFields);
	void updateCSVFromDialogVL_Vertical_reflector(const QString& fileName, const Ui::VL_Vertical_reflector& ui, const QStringList& matchedFields);
	void updateCSVFromDialogMS_Milestones(const QString& fileName, const Ui::MS_Milestones& ui, const QStringList& matchedFields);

	

	void onReferenceZoomClicked();

	void handleMatchFound(const QStringList& matchedFields);
	void deleteMatchingRowFromCSV(const QString& fileName, const QStringList& matchedFields);
	void removePointFromTempCloud(ccPointCloud* cloud, double x, double y, double z);
	void removePointFromOriginalCloud(ccPointCloud* cloud, double x, double y, double z);

	double UTMToLongitude(double utmZ, double utmX, double utmY) const;
	double UTMToLatitude(double utmZ, double utmX, double utmY) const;
	void createPolyline(const CCVector3& point1, const CCVector3& point2);

	bool bVertical_reflector = false;
	bool bMilestones = false;
	bool bAccess = false;
	bool bExtra_paved_area = false;
	bool bDownspout = false;
	bool bHorizontal_reflector_point = false;
	bool bVertical_Signs = false;
	bool bIntersections = false;
	bool bLighting = false;
	bool bLinks = false;
	bool bOverpass = false;
	bool bRailway_crossing = false;
	bool bRoundabout = false;
	bool bRoad_marking_point = false;
	bool bSign_support = false;
	bool bTraffic_calming_elements = false;
	bool bTraffic_lights = false;
	bool bVariable_message_panel = false;
	bool Original_Data_Cloud1 = false;

	bool csvReading = false;
	bool ImageZoom = false;
	bool Increment = false;
	bool Decrement = false;
	bool GoogleMap = false;
	bool AssertCount = false;
	bool move = false;
	bool addNew = false;
	bool moveSphere = false;
	bool addNewSphere = false;
	bool camera = false;
	bool DeleteSphere = false;
	bool reference_point = false;
	bool grid_view = false;
	bool Z_value = false;
	bool original = false;
	bool reference_information = false;

	bool dis1 = false;
	bool dis2 = false;
	bool dis3 = false;
	bool dis4 = false;

	QString selected_Path;
	QString selectedPath;
	QString m_active_bool;
	int row_Count;
	ccSphere* sphereV = nullptr;
	CCVector3d scale;
	QString active_Point_layer;

	bool Reference_matchFound;
	QString filename;
	ccColor::Rgb newColor;
	ccColor::Rgb Color;
	ccColor::Rgba linecolor;
	double matchedX;
	double matchedY;
	double matchedZ;

	double matchedX1;
	double matchedY1;
	double matchedZ1;

	ccPointCloud* intersectionCloud1 ;
	ccPointCloud* intersectionCloud2 ;
	ccPointCloud* intersectionCloud3 ;
	ccPointCloud* intersectionCloud4 ;
	ccPointCloud* intersectionCloud5 ;
	ccPointCloud* intersectionCloud6 ;
	ccPointCloud* intersectionCloud7 ;
	ccPointCloud* intersectionCloud8 ;
	ccPointCloud* intersectionCloud9 ;
	ccPointCloud* intersectionCloud10 ;
	ccPointCloud* intersectionCloud11 ;
	ccPointCloud* intersectionCloud12 ;
	ccPointCloud* intersectionCloud13 ;
	ccPointCloud* intersectionCloud14 ;
	ccPointCloud* intersectionCloud15 ;
	ccPointCloud* intersectionCloud16 ;
	ccPointCloud* intersectionCloud17 ;
	ccPointCloud* intersectionCloud18 ;
	ccPointCloud* newCloud = nullptr;
	ccPointCloud* newCloud_1 = nullptr;

	QList<QStringList> dataList;
	QList<QStringList> itemList;

	QString currentView;
	QString UniqueID;;
	QString ImageName;
	double heading;
	double headingInRadians;
	double XInRadians;
	double ZInRadians;
	cc2DLabel* currentLabel = nullptr;
	ccSphere* reference_sphere1 = nullptr;
	ccSphere* reference_sphere2 = nullptr;

	cc2DLabel* label = nullptr;
	ccPointCloud* cloudpoint1 = nullptr;

	QString currentCategory;
	QMap<QString, QStringList> categoryMap;
	QMap<QString, QMap<QString, QString>> valueConditionMap;
	QMap<QString, QList<QMap<QString, QString>>> conditionMap;

	QString lastColumnValue;
	QString LastX;
	QString LastY;
	QString LastZ;

	double distance;
	double distance1;
	double distance2;
	double distance3;
	double distance4;

	ccPolyline* Stored_polyline = nullptr;

	ccHObject* pointsEntity = nullptr;
	ccPointCloud* pointCloud;
	QString directoryPathName;
	CCVector3d cameraPos;

	ccHObject* m_currentBoundingBox = nullptr;
	ccBox* m_BoundingBox = nullptr;
	ccHObject* m_currentBoundingBox1 = nullptr;
	ccPointCloud* cloud;

	ccPointCloud* Temporary_cloud_data = nullptr;
	ccPointCloud* Original_cloud_data = nullptr;
	ccPointCloud* Reference_Original_cloud_data = nullptr;
	ccPointCloud* Cloud_reference = nullptr;

	ccHObject* m_clickedEntity;
	ccPickingListener* item;
	bool hasCloned = false;
	ccGLWindow* newtargetWin;
	CCVector3d Pd;
	QString formattedPoint;
	QString ActiveScalarField;

	double m_selectedX;
	double m_selectedY;
	double m_selectedZ;
	double scaleX;
	double scaleY;
	double scaleZ;

	double A;
	double B;
	double C;
	QString E;
	QString F;
	QString G;

	int m_clickedPointIndex;
	QSet<ccHObject*> m_toSegment;
	CCVector3 minCorner_1;
	CCVector3 maxCorner_1;

	Ui::VL_Vertical_reflector VL_Vertical_reflectorUi;
	Ui::MS_Milestones MS_MilestonesUi;
	Ui::AC_Access AC_AccessUi;
	Ui::EP_Extra_paved_area EP_Extra_paved_areaUi;
	Ui::DS_Downspout DS_DownspoutUi;
	Ui::LT_Lighting LT_LightingUi;
	Ui::LK_Links LK_LinksUi;
	Ui::OP_Overpass OP_OverpassUi;
	Ui::TC_Traffic_calming_elements TC_Traffic_calming_elementsUi;
	Ui::VM_Variable_message_panel VM_Variable_message_panelUi;
	Ui::IS_Intersections IS_IntersectionsUi;
	Ui::RC_Railway_crossing RC_Railway_crossingUi;
	Ui::RD_Roundabout RD_RoundaboutUi;
	Ui::TL_Traffic_lights TL_Traffic_lightsUi;
	Ui::SS_Sign_support SS_Sign_supportUi;
	Ui::VS_Vertical_Signs VS_Vertical_SignsUi;
	Ui::HP_Horizontal_reflector_point HP_Horizontal_reflector_pointUi;
	Ui::RP_Road_marking_point RP_Road_marking_pointUi;
	Ui::Z_Value_Evaluation Z_Value_EvaluationUi;

	Ui::Assert_Count* Assert_Count = nullptr;

	bool firstPointPicked = false;
	std::vector<CCVector3> m_pickedPoints; // Store CCVector3 points

private:
	std::vector<cc2DLabel*> picked_labels;
	ccHObject* m_clickedSphereEntity;

	QMap<QString, ccSphere*> m_spheresMap;
	/*std::vector<cc2DLabel*> picked_labels;*/

	QStringList m_copiedValues_1;
	QStringList m_copiedValues_2;
	QStringList m_copiedValues_3;
	QStringList m_copiedValues_4;
	QStringList m_copiedValues_5;
	QStringList m_copiedValues_6;
	QStringList m_copiedValues_7;
	QStringList m_copiedValues_8;
	QStringList m_copiedValues_9;
	QStringList m_copiedValues_10;
	QStringList m_copiedValues_11;
	QStringList m_copiedValues_12;
	QStringList m_copiedValues_13;
	QStringList m_copiedValues_14;
	QStringList m_copiedValues_15;
	QStringList m_copiedValues_16;
	QStringList m_copiedValues_17;
	QStringList m_copiedValues_18;
	

	QStringList comboBoxValue;

signals:
	void matchFound(const QStringList& matchedFields);

signals:
	void matchSphereFound(const QStringList& matchedFields);

signals:
	void matchupdatedFound(const QStringList& UpdatedFields);

protected:

	//! Generic method to process picked points
	virtual void processPickedPoint(const PickedItem& picked) = 0;

	//! Picking hub
	ccPickingHub* m_pickingHub;

	ccGLWindowInterface* m_Win;
	ccGLWindowInterface* m_Win2;

	ccGui::ParamStruct m_parameters;

	void collectLasEntities();

	void processLasEntity(ccHObject* entity, const CCVector3& minCorner, const CCVector3& maxCorner);

	ccPointCloud* createFilteredPointCloud(ccGenericPointCloud* cloud, const CCVector3& minCorner, const CCVector3& maxCorner);

	void handleScalarFieldActivation(ccGenericPointCloud* cloud, ccPointCloud* newCloud);

	void copyGlobalShiftAndScalarFields(ccGenericPointCloud* sourceCloud, ccPointCloud* targetCloud);

	void copyPointAttributes(ccGenericPointCloud* sourceCloud, ccPointCloud* targetCloud, unsigned pointIndex);

	void finalizeNewCloud(ccPointCloud* newCloud, ccGenericPointCloud* originalCloud);

	void setupNewCloudDisplay(ccPointCloud* cloud);
};

#endif
