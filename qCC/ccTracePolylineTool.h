#pragma once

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

//Local
#include "ccOverlayDialog.h"
#include "ccPickingListener.h"

//qCC_db
#include <ccGenericGLDisplay.h>
#include <cc2DLabel.h>
#include <unordered_set>
#include <geos/geom/LineString.h>
#include <geos/geom/GeometryFactory.h>
#include <memory>

//system
#include <vector>
#include <ui_CU_Curb.h>
#include <ui_GR_Guardrail_1.h>
#include <ui_GT_Gutter.h>
#include <ui_HR_Horizontal_reflector.h>
#include <ui_LE_Beak_lines.h>
#include <ui_ME_Mesh.h>
#include <ui_NB_Noise_barrier_1.h>
#include <ui_PT_Parapet.h>
#include <ui_RL_Railing.h>
#include <ui_RM_Road_Marking_Lines.h>
#include <ui_WA_Wall.h>
#include <ui_GD_Guardrails.h>
#include <qset.h>

//Polygon
#include <ui_BS_Bus_stop_area.h>
#include <ui_CR_Crossing.h>
#include <ui_DI_Ditch_1.h>
#include <ui_DL_Duplications_roads_and_lanes.h>
#include <ui_FM_Firm.h>
#include <ui_ID_Island.h>
#include <ui_PC_Pedestrian_crossing.h>
#include <ui_PV_Sidewalk.h>
#include <ui_RA_Rest_area.h>
#include <ui_RG_Road_marking_area.h>
#include <ui_SH_Shoulder.h>
#include <ui_SL_Slope.h>
#include <ui_TN_Tunnel.h>
#include <ui_UP_Underpass.h>


#include <ccGLWindow.h>
#include <ccBox.h>

#include <ccGLWindow.h>

class ccPolyline;
class ccPointCloud;
class ccGLWindowInterface;
class ccPickingHub;

namespace Ui
{
	class TracePolyLineDlg;
}

//! Graphical Polyline Tracing tool
class ccTracePolylineTool : public ccOverlayDialog, public ccPickingListener
{
	Q_OBJECT

public:
	//! Default constructor
	explicit ccTracePolylineTool(ccPickingHub* pickingHub, QWidget* parent);
	//! Destructor
	virtual ~ccTracePolylineTool();

	//inherited from ccOverlayDialog
	virtual bool linkWith(ccGLWindowInterface* win) override;
	virtual bool start() override;
	virtual void stop(bool accepted) override;

	struct VertexInfo
	{
		QString vertex;   // Vertex coordinates as a string
		int index;        // Index where the vertex is added
	};

	struct PolylineData
	{
		ccPolyline* polyline;
		ccColor::Rgb lineColor;

		PolylineData(ccPolyline* p = nullptr, const ccColor::Rgb& c = ccColor::Rgb())
			: polyline(p), lineColor(c) {}
	};

	struct LayerMapResult
	{
		QMap<QString, PolylineData>* map;
		QString name;
	};

	QList<VertexInfo> addedVertices;
	bool merge = false;
	void polyline_Merge();
	QString selected_Path;
	QString selected_Path_Polygon;

	QString targetLayer;
	QString formattedList;
	QString GlobalformattedList;
	QString key;
	QString ReferenceKey;
	QString polylineKey;
	QString MatchKey;
	QString Reference_MatchKey;
	QString newKey;
	QString UpdateKeyValue;
	QStringList matchedPolylineMove;
	QString newVertex = nullptr;
	QString polyline;
	QList<QStringList> itemList;
	QList<QStringList> addedPolylinesList;
	QStringList CopiedVertexValues;
	QStringList mainFields_Values;
	QStringList AppendValues;

	QString ModifiedPolylineColor;
	QString modifiedPolylineKey;

	QString directoryPathName;
	QList<QStringList> dataList;
	QString currentView;
	QString ImageName;
	ccHObject* pointsEntity = nullptr;
	ccPointCloud* pointCloud;
	ccPolyline* DeleteReferPolyline = nullptr;

	std::vector<CCVector3> m_pickedPoints;
	QString lastColumnValue;
	QString LastX;
	QString LastY;
	QString LastZ;
	QString Default_Csv_File_Name;
	QStringList p_BoundingBoxpointList;
	QStringList PolylineVertexList;
	QList<QStringList> m_CopiedPolylines;
	ccPointCloud* Cloud_reference = nullptr;

	double distance;
	double OffSetDistance;
	bool move = false;
	bool addNew = false;
	double distance1;
	double distance2;
	double distance3;

	bool dis1 = false;
	bool dis2 = false;
	bool dis3 = false;
	bool OffSetDis = false;
	bool Reference_Update = false;
	bool Polygon_reference_merge = false;
	bool Line_ref_merge = false;

	ccPolyline* Stored_polyline = nullptr;
	cc2DLabel* currentLabel = nullptr;
	QString refernce_key_from_point;

	QString active_layer;
	QString active_layer_delete;
	QString active_layer_fileName = nullptr;

	std::unordered_set<int> entIDs;
	ccHObject* m_currentBoundingBox = nullptr;
	ccBox* m_BoundingBox = nullptr;
	ccBox* StartEndBB = nullptr;


	QString MatchedColor;
	QStringList centerList;
	QStringList centerListPolygon;


	ccPolyline* Refer_polyline_db;
	int ColumnCount;

	bool pointInformation = false;
	bool line_created = false;
	bool csv_load = false;
	bool csv_polygon = false;
	bool MoveVertex = false;
	bool append = false;
	bool split = false;
	bool no_replace = false;
	bool insert_point = false;
	bool Increment = false;
	bool Decrement = false;

	bool CC_Copy = false;

	bool bCurb = false;
	bool bGuardrail = false;
	bool bGutter = false;
	bool bHorizontal_reflector = false;
	bool bBeak_lines = false;
	bool bMesh = false;
	bool bNoise_barrier = false;
	bool bParapet = false;
	bool bRailing = false;
	bool bRoad_Marking_Lines = false;
	bool bWall = false;
	bool bGuardrails_1 = false;

	bool Curb_key = false;
	bool Guardrails_key = false;
	bool Gutter_key = false;
	bool Horizontal_reflector_key = false;
	bool Beak_lines_key = false;
	bool Mesh_key = false;
	bool Noise_barrier_key = false;
	bool Parapet_key = false;
	bool Railing_key = false;
	bool Road_Marking_Lines_key = false;
	bool Wall_key = false;
	bool bsplit_Key = false;
	bool bEdge_key = false;
	bool Multiple_selection_key = false;
	
	bool Bus_stop_area_key = false;
	bool Crossing_key = false;
	bool Ditch_key = false;
	bool Duplications_roads_key = false;
	bool Firm_key = false;
	bool Island_key = false;
	bool Pedestrian_crossing_key = false;
	bool Sidewalk_key = false;
	bool Rest_area_key = false;
	bool Road_marking_area_key = false;
	bool Shoulder_key = false;
	bool Slope_key = false;
	bool Tunnel_key = false;
	bool Underpass_key = false;

	bool bBus_stop_area = false;
	bool bCrossing = false;
	bool bDitch = false;
	bool bDuplications_roads = false;
	bool bFirm = false;
	bool bIsland = false;
	bool bPedestrian_crossing = false;
	bool bSidewalk = false;
	bool bRest_area = false;
	bool bRoad_marking_area = false;
	bool bShoulder = false;
	bool bSlope = false;
	bool bTunnel = false;
	bool bUnderpass = false;
	bool bSplit_Polygon = false;
	bool bl_merge = false;
	
	bool bCopy = false;
	bool bCopyReference = false;
	bool offset_line = false;
	bool layer_conversion = false;
	bool referencecolor = false;
	bool merge_line = false;
	bool undo = false;
	bool deleteUndo = false;
	bool extent = false;
	bool snap = false;
	bool vertex_snap = false;
	bool vertex_snap_1 = false;
	bool bEdge = false;
	bool bP_Convert = false;
	bool brefenceLine = false;
	bool Multiple_Selection = false;

	bool current_view = false;
	bool Google_Map = false;

	QStringList matchedPolygons;
	QStringList SelectedMatchedPolylines;
	QStringList SelectedMultiplePolygon;
	std::vector<QStringList> resultPolygons;
	std::vector<QStringList> InputPolygonForMerge;
	std::vector<QStringList> OutPutPolygonForMerge;
	QString PolygonFileName;

	std::vector<QStringList> InputPolyline;
	std::vector<QStringList> OutputPolyline;
	QStringList UpdatedReferencePolyline;

	std::vector<QStringList> resultLines;
	std::vector<QStringList> InputLinesForMerge;
	std::vector<QStringList> OutPutLinesForMerge;



	QStringList m_selectedLine1;
	QStringList m_selectedLine2;
	QString UpdatedcreatedPolyline;

	ccColor::Rgb Poly_linecolor;
	QString active_layer_1;

	int MatchedGuardrailindex = 0;

	double scaleX;
	double scaleY;
	double scaleZ;

	double SourceX;
	double SourceY;
	double SourceZ;

	double m_selectedX;
	double m_selectedY;
	double m_selectedZ;

	double n_selectedX;
	double n_selectedY;
	double n_selectedZ;

	double clickedVertex_X;
	double clickedVertex_Y;
	double clickedVertex_Z;

	int vertexIndexInBox;
	int Index;

	QString formattedX;
	QString formattedY;
	QString formattedZ;

	QString ReferenceX;
	QString ReferenceY;
	QString ReferenceZ;

	QString Distance;
	std::string Direction;
	QString NewGeom_data;
	std::string NewGeom;

	QList<QStringList> m_CU_Curb_list;
	QList<QStringList> m_GR_Guardrail_list;
	QList<QStringList> m_GT_Gutter_list;
	QList<QStringList> m_HR_Horizontal_reflector_list;
	QList<QStringList> m_Beak_lines_list;
	QList<QStringList> m_ME_Mesh_list;
	QList<QStringList> m_NB_Noise_barrier_list;
	QList<QStringList> m_PT_Parapet_list;
	QList<QStringList> m_RL_Railing_list;
	QList<QStringList> m_RM_Road_Marking_Lines_list;
	QList<QStringList> m_WA_Wall_list;
	QList<QStringList> m_GD_Guardrails_list;
	QList<QStringList> m_referenceline_list;
	QList< QStringList>m_Lmerge_list;


	QList<QStringList> m_BS_Bus_stop_area_list;
	QList<QStringList> m_CR_Crossing_list;
	QList<QStringList> m_DI_Ditch_1_list;
	QList<QStringList> m_DL_Duplications_roads_list;
	QList<QStringList> m_FM_Firm_list;
	QList<QStringList> m_ID_Island_list;
	QList<QStringList> m_PC_Pedestrian_crossing_list;
	QList<QStringList> m_PV_Sidewalk_list;
	QList<QStringList> m_RA_Rest_area_list;
	QList<QStringList> m_RG_Road_marking_area_list;
	QList<QStringList> m_SH_Shoulder_list;
	QList<QStringList> m_SL_Slope_list;
	QList<QStringList> m_TN_Tunnel_list;
	QList<QStringList> m_UP_Underpass_list;

	std::map<QString, QMap<QString, PolylineData>*> m_layerMapPointers;

	QMap<QString, PolylineData> m_CU_Curb_list_map;
	QMap<QString, PolylineData> m_GR_Guardrail_list_map;
	QMap<QString, PolylineData> m_GT_Gutter_list_map;
	QMap<QString, PolylineData> m_HR_Horizontal_reflector_list_map;
	QMap<QString, PolylineData> m_Beak_lines_list_map;
	QMap<QString, PolylineData> m_ME_Mesh_list_map;
	QMap<QString, PolylineData> m_NB_Noise_barrier_list_map;
	QMap<QString, PolylineData> m_PT_Parapet_list_map;
	QMap<QString, PolylineData> m_RL_Railing_list_map;
	QMap<QString, PolylineData> m_RM_Road_Marking_Lines_list_map;
	QMap<QString, PolylineData> m_WA_Wall_list_map;
	QMap<QString, PolylineData> m_GD_Guardrails_list_map;
	QMap<QString, PolylineData> m_referenceline_list_map;
	QMap<QString, PolylineData> m_lmerge_list_map;


	QMap<QString, PolylineData> m_BS_Bus_stop_area_list_map;
	QMap<QString, PolylineData> m_CR_Crossing_list_map;
	QMap<QString, PolylineData> m_DI_Ditch_1_list_map;
	QMap<QString, PolylineData> m_DL_Duplications_roads_list_map;
	QMap<QString, PolylineData> m_FM_Firm_list_map;
	QMap<QString, PolylineData> m_ID_Island_list_map;
	QMap<QString, PolylineData> m_PC_Pedestrian_crossing_list_map;
	QMap<QString, PolylineData> m_PV_Sidewalk_list_map;
	QMap<QString, PolylineData> m_RA_Rest_area_list_map;
	QMap<QString, PolylineData> m_RG_Road_marking_area_list_map;
	QMap<QString, PolylineData> m_SH_Shoulder_list_map;
	QMap<QString, PolylineData> m_SL_Slope_list_map;
	QMap<QString, PolylineData> m_TN_Tunnel_list_map;
	QMap<QString, PolylineData> m_UP_Underpass_list_map;


	QList<QStringList> active_line_list;
	QString colorName;
	QString ReferenceQkey;
	ccPolyline* matchedPolyline = nullptr; // Store matched polyline
	QString M_Refer_Color;

	ccHObject* obj = nullptr;
	ccPolyline* ex_polyline = nullptr;
	ccPolyline* ClosedPolyline = nullptr;
	ccPointCloud* cloudpoint1 = nullptr;

	QString Referencekey_VSnapp;
	int m_snapVertexIndex;
	int m_VSnappPolylineIndex;
	QStringList matchedPolylines_RelatedToVSnapp;
	QString VSnapplinecolor;
	QString VSnappfileName;

	Ui::CU_Curb CU_CurbUi;
	Ui::GR_Guardrail GR_GuardrailUi;
	Ui::GT_Gutter GT_GutterUi;
	Ui::HR_Horizontal_reflector HR_Horizontal_reflectorUi;
	Ui::LE_Beak_lines LE_Beak_linesUi;
	Ui::ME_Mesh ME_MeshUi;
	Ui::NB_Noise_barrier NB_Noise_barrierUi;
	Ui::PT_Parapet PT_ParapetUi;
	Ui::RL_Railing RL_RailingUi;
	Ui::RM_Road_Marking_Lines RM_Road_Marking_LinesUi;
	Ui::WA_Wall WA_WallUi;
	Ui::GD_Guardrails GR_GuardrailsUi;

	Ui::BS_Bus_stop_area BS_Bus_stop_areaUi;
	Ui::CR_Crossing CR_CrossingUi;
	Ui::DI_Ditch DI_DitchUi;
	Ui::DL_Duplications_roads_and_lanes DL_Duplications_roads_and_lanesUi;
	Ui::FM_Firm FM_FirmUi;
	Ui::ID_Island ID_IslandUi;
	Ui::PC_Pedestrian_crossing PC_Pedestrian_crossingUi;
	Ui::PV_Sidewalk PV_SidewalkUi;
	Ui::RA_Rest_Area RA_Rest_AreaUi;
	Ui::RG_Road_marking_area RG_Road_marking_areaUi;
	Ui::SH_Shoulder SH_ShoulderUi;
	Ui::SL_Slope SL_SlopeUi;
	Ui::TN_Tunnel TN_TunnelUi;
	Ui::UP_Underpass UP_UnderpassUi;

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
	QStringList m_copiedValues_19;
	QStringList m_copiedValues_20;
	QStringList m_copiedValues_21;
	QStringList m_copiedValues_22;
	QStringList m_copiedValues_23;
	QStringList m_copiedValues_24;
	QStringList m_copiedValues_25;
	QStringList m_copiedValues_26;

	QStringList Stored_polyline_to_merge;
	QStringList Copy_new_Polyline;
	ccGLWindow* m_secondaryWin = nullptr;
	CCVector3d scale;

	QString currentCategory;
	QMap<QString, QStringList> categoryMap;
	QMap<QString, QMap<QString, QString>> valueConditionMap;
	QMap<QString, QList<QMap<QString, QString>>> conditionMap;

	QMap<QString, ccPolyline*> m_polylinesMap;
	QMap<QString, ccPolyline*> m_CsvpolylinesMap;

	struct PolylineInfo_1
	{
		QString key;
		QString colorName;
	};

	// Store all results: key will be the Qkey, value will be PolylineInfo
	std::map<QString, PolylineInfo_1> matchedPolylines;
	bool delete_multiple = false;

	bool m_returnKeyUsed = false;

private:
	bool m_isDrawing = false; // set true when user starts drawing; false on apply/cancel
	QSet<int> m_blockedWhileDrawing;

protected:

	void append_point();
	void PointPropertiesDisplay();

	void line_CU_Curb();
	void line_GR_Guardrail();
	void line_GT_Gutter();
	void line_HR_Horizontal_reflector();
	void line_LE_Beak_lines();
	void line_ME_Mesh();
	void line_NB_Noise_barrier();
	void line_PT_Parapet();
	void line_RL_Railing();
	void line_RM_Road_Marking_Lines();
	void line_WA_Wall();
	void line_GD_Guardrails();
	void line_Edge();
	void refreenceline_select();
	void line_merge_Geos();

	//Polygon
	void Polygon_BS_Bus_stop_area();
	void Polygon_CR_Crossing();
	void Polygon_DI_Ditch();
	void Polygon_DL_Duplications_roads_and_lanes();
	void Polygon_FM_Firm();
	void Polygon_ID_Island();
	void Polygon_PC_Pedestrian_crossing();
	void Polygon_PV_Sidewalk();
	void Polygon_RA_Rest_area();
	void Polygon_RG_Road_marking_area();
	void Polygon_SH_Shoulder();
	void Polygon_SL_Slope();
	void Polygon_TN_Tunnel();
	void Polygon_UP_Underpass();
	void Polygon_Load_Csv();
	void Convert_LinetoPolygon();

	void ChangeVertexPostion();
	void split_button();
	void insert_point_list();
	void line_offset();
	void line_extend();
	void line_snap();
	void line_Layer_Conversion();
	void line_Merge();
	void SearchLine();
	void Line_Vertex_Snap();
	void line_Direction();
	void line_Reverse();

	void no_replace_point();
	void shapefile();

	void activateIncrement();
	void activateDecrement();
	void activateCurrent_View();
	void activateCsv();
	double UTMToLongitude(double utmZ, double utmX, double utmY) const;
	double UTMToLatitude(double utmZ, double utmX, double utmY) const;
	void activateGoogleMap();
	void Create_csv_path();

	void load_csv_file();
	void Copy_button();
	void ReferenceCopy_button();
	void activate_cut_section();
	void onZoomButtonClicked();
	void onZoomClicked();
	void zoomToBoundingBox(const CCVector3& minCorner, const CCVector3& maxCorner);
	void onZoomClicked1();
	void setCameraFocalLength(ccGLWindowInterface* win, double focalLength);
	bool findSnapTargetInOtherPolylines(const CCVector3d& pickedPoint, double tolerance, const QString& excludeKey, const QString& activeMapList, CCVector3d& snappedPoint, QString& snappedKey, int& snappedIndex);
	void ErrorFinding(const QString& message);
	void Multiple_Selection_Polygon();

	ccPolyline* drawPolyline(const std::vector<CCVector3>& vertexList, const QString& active_layer, const ccColor::Rgb& linecolor);

	bool GetPolylineConfig(const QString& matchedColor, QString& modifiedPolylineColor, QString& active_layer, QString& fileName, ccColor::Rgb& linecolor, QList<QStringList>& active_line_list, int& columnCount );

	QMap<QString, PolylineData>* getLayerMapFromActiveLayer(const QString& active_layer);

	void onRightClickInTunnel(int x, int y);

	bool eventFilter(QObject* obj, QEvent* event);

	int mergeLinesWithZ(const std::vector<QStringList>& inputLines, std::vector<QStringList>& outputLines);

	ccGLMatrixd getMatrix();
	CCVector3d extractEulerAngles(const ccGLMatrixd& mat);
	void checkIfTopView(ccGLWindowInterface* win);
	double heading;
	double XInRadians;
	double ZInRadians;

	ccColor::Rgb linecolor_Append;
	QString filename_append;

	double phi;
	double theta;
	double psi;

	int Bounding_box(double buffer_value, const QString& vertexCoordinates, double X, double Y, double Z);



	void apply();
	void cancel();
	void exportLine();

	inline void continueEdition()
	{
		ccLog::Print("@@@@@@@@@@@@@@@@ extend triggered @@@@@@@@@@@@@@@@@");

		Increment = false;
		Decrement = false;
		current_view = false;

		if (active_layer == "bCurb")
		{
			bCurb = true;
		}
		else if (active_layer == "bGutter")
		{
			bGutter = true;
		}
		else if (active_layer == "bGuardrails_1")
		{
			bGuardrails_1 = true;
		}
		else if (active_layer == "bHorizontal_reflector")
		{
			bHorizontal_reflector = true;
		}
		else if (active_layer == "bBeak_lines")
		{
			bBeak_lines = true;
		}
		else if (active_layer == "bMesh")
		{
			bMesh = true;
		}
		else if (active_layer == "bNoise_barrier")
		{
			bNoise_barrier = true;
		}
		else if (active_layer == "bParapet")
		{
			bParapet = true;
		}
		else if (active_layer == "bRailing")
		{
			bRailing = true;
		}
		else if (active_layer == "bRoad_Marking_Lines")
		{
			bRoad_Marking_Lines = true;
		}
		else if (active_layer == "bWall")
		{
			bWall = true;
		}
		else if (active_layer == "bCrossing")
		{
			bCrossing = true;
		}
		else if (active_layer == "bBus_stop_area")
		{
			bBus_stop_area = true;
		}
		else if (active_layer == "bDitch")
		{
			bDitch = true;
		}
		else if (active_layer == "bDuplications_roads")
		{
			bDuplications_roads = true;
		}
		else if (active_layer == "bFirm")
		{
			bFirm = true;
		}
		else if (active_layer == "bIsland")
		{
			bIsland = true;
		}
		else if (active_layer == "bPedestrian_crossing")
		{
			bPedestrian_crossing = true;
		}
		else if (active_layer == "bSidewalk")
		{
			bSidewalk = true;
		}
		else if (active_layer == "bRest_area")
		{
			bRest_area = true;
		}
		else if (active_layer == "bRoad_marking_area")
		{
			bRoad_marking_area = true;
		}
		else if (active_layer == "bShoulder")
		{
			bShoulder = true;
		}
		else if (active_layer == "bSlope")
		{
			bSlope = true;
		}
		else if (active_layer == "bTunnel")
		{
			bTunnel = true;
		}
		else if (active_layer == "bUnderpass")
		{
			bUnderpass = true;
		}

		restart(false);
	}
	inline void resetLine() { restart(true); }

	void closePolyLine(int x = 0, int y = 0); //arguments for compatibility with ccGlWindow::rightButtonClicked signal
	void updatePolyLineTip(int x, int y, Qt::MouseButtons buttons);

	void reload();

	void onWidthSizeChanged(int);

	//! To capture overridden shortcuts (pause button, etc.)
	void onShortcutTriggered(int);

	//! Inherited from ccPickingListener
	virtual void onItemPicked(const PickedItem& pi) override;

	void Distance_1();
	void Distance_Offset();
	void createPolyline(const CCVector3& point1, const CCVector3& point2);


	void deletePolylineByKey(const QString& keyToDelete);
	//void deletePolyline(const QString& keyToDelete);
	void deletePolyline(const QString& active_layer, const QString& keyToDelete, const ccColor::Rgb& color);

	void printPolylinesInMap();
	void printPolylinesInMap(const QString& keyToFind);

	void compareWithLineStringZ(const QString& fileName, const QString& matchKey);
	void handleMatchFound(const QStringList& matchedFields);

	bool populate_data(QString activeLayer);

	/*void populate_data(QString activeLayer);*/

	void compareAndCopyRowBasedOnSelectedKey(const QString& fileName, const QString& matchKey);

	void deleteVertexInCsvLineStringZAndUpdate(const QString& csvName, const QString& matchKey, const QString& updateKey, int vertexIndex, int ColumnSize);

	void AddandUpdateVertexInCsvLineStringZ(const QString& csvName, const QString& matchKey, const QString& updateKey, int vertexIndex, const QString& vertexCoordinates, int ColumnSize);

	void CopyandUpdateCsvFile(const QString& csvName, const QString& matchKey, const QList<QStringList>& SplitPolylineValues, int ColumnSize);

	void SplitandUpdateCsvFile(const QString& csvName, const QString& matchKey, const QList<QStringList>& SplitPolylineValues, int ColumnSize);

	void ExtendandUpdateVertexInCsvLineStringZ(const QString& csvName, const QString& matchKey, const QString& updateKey, const QStringList& updatedPolylineValues, int ColumnSize);

	

	std::vector<std::string> getSplitLineString(std::string StrLineString, double offset_distance, double dPointX, double dPointY, double dPointZ);

	std::string GetMovedLineCoordinate(std::string StrLineString, double dSourcePointX, double dSourcePointY, double dDestPointX, double dDestPointY);

	void MergeandUpdateCsvFile(const QString& csvName, const QString& matchKey, const QStringList& StoredKey, int ColumnSize, const QString& mergedLineString);

	void SplitandUpdateCsvFileWithRespectToPolygon(const QString& csvName, const QString& matchKey, const QList<QStringList>& SplitPolylineValues, int ColumnSize);

	void Merge_DeleteAndAppendPolygonInCsv(const QString& csvName, const QString& matchKey, const QStringList& StoredKey, int ColumnSize, const QString& mergedPolygonString);

	int splitPolygon(const QStringList& polygonVertices, const QStringList& lineVertices, std::vector<QStringList>& outputPolygons);

	int mergePolygonsWithZ(const std::vector<QStringList>& inputPolygons, std::vector<QStringList>& outputPolygons);

	int LinesToPolygon(std::vector<QStringList>& inputLines, std::vector<QStringList>& outputPolygons, QStringList& UpdatedReferencePolyline);

	void compareAndReplaceModifiedPolylineRow(const QString& fileName, const QString& matchKey, const QString& updatedGeometry);

	std::string getLineGeomWithNewPoint(std::string StrLineString, double offset_distance, double dPointX, double dPointY, double dPointZ);

	std::string GetOffsetLineCoordinate(std::string StrLineString, double offset_distance, std::string set_shift, std::string geomType);

	void openCU_CurbMatchDialogPolyline(const QStringList& matchedFields);
	void openGR_GuardrailMatchDialogPolyline(const QStringList& matchedFields);
	void openGT_GutterMatchDialogPolyline(const QStringList& matchedFields);
	void openHR_Horizontal_reflectorMatchDialogPolyline(const QStringList& matchedFields);
	void openLE_Beak_linesMatchDialogPolyline(const QStringList& matchedFields);
	void openME_MeshMatchDialogPolyline(const QStringList& matchedFields);
	void openNB_Noise_barrierMatchDialogPolyline(const QStringList& matchedFields);
	void openPT_ParapetMatchDialogPolyline(const QStringList& matchedFields);
	void openRL_RailingMatchDialogPolyline(const QStringList& matchedFields);
	void openRM_Road_Marking_LinesMatchDialogPolyline(const QStringList& matchedFields);
	void openWA_WallMatchDialogPolyline(const QStringList& matchedFields);
	void openGD_GuardrailsMatchDialogPolyline(const QStringList& matchedFields);



	void openBS_Bus_stop_areaMatchDialogPolyline(const QStringList& matchedFields);
	void openCR_CrossingMatchDialogPolyline(const QStringList& matchedFields);
	void openDI_DitchMatchDialogPolyline(const QStringList& matchedFields);
	void openDL_Duplications_roadsMatchDialogPolyline(const QStringList& matchedFields);
	void openFM_FirmMatchDialogPolyline(const QStringList& matchedFields);
	void openPC_Pedestrian_crossingMatchDialogPolyline(const QStringList& matchedFields);
	void openPV_SidewalkMatchDialogPolyline(const QStringList& matchedFields);
	void openRA_Rest_areaMatchDialogPolyline(const QStringList& matchedFields);
	void openSH_ShoulderMatchDialogPolyline(const QStringList& matchedFields);
	void openSL_SlopeMatchDialogPolyline(const QStringList& matchedFields);
	void openTN_TunnelMatchDialogPolyline(const QStringList& matchedFields);
	void openUP_UnderpassMatchDialogPolyline(const QStringList& matchedFields);
	void openRG_Road_marking_areaMatchDialogPolyline(const QStringList& matchedFields);
	void openID_IslandMatchDialogPolyline(const QStringList& matchedFields);

	void Split_Polygon_Selected();
	void Merge_Selected_Polygon();


	void compareAndDeleteRowBasedOnSelectedKey(const QString& fileName, const QString& matchKey);
	void InsertandUpdateVertexInCsvLineStringZ(const QString& csvName, const QString& matchKey, const QString& updateKey, const QStringList& updatedPolylineValues, int ColumnSize);

	void ReverseandUpdateLineStringZ(const QString& csvName, const QString& matchKey, const QString& updateKey, const QString& updatedPolylineValues, int ColumnSize);

	void updateCU_CurbCSVFromDialogPolyline(const QString& fileName, const Ui::CU_Curb& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateGR_GuardrailCSVFromDialogPolyline(const QString& fileName, const Ui::GR_Guardrail& ui, const QStringList& matchedFields);
	void updateGT_GutterCSVFromDialogPolyline(const QString& fileName, const Ui::GT_Gutter& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateHR_Horizontal_reflectorCSVFromDialogPolyline(const QString& fileName, const Ui::HR_Horizontal_reflector& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateLE_Beak_linesCSVFromDialogPolyline(const QString& fileName, const Ui::LE_Beak_lines& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateME_MeshCSVFromDialogPolyline(const QString& fileName, const Ui::ME_Mesh& ui, const QStringList& matchedFields);
	void updateNB_Noise_barrierCSVFromDialogPolyline(const QString& fileName, const Ui::NB_Noise_barrier& ui, const QStringList& matchedFields);
	void updatePT_ParapetCSVFromDialogPolyline(const QString& fileName, const Ui::PT_Parapet& ui, const QStringList& matchedFields);
	void updateRL_RailingCSVFromDialogPolyline(const QString& fileName, const Ui::RL_Railing& ui, const QStringList& matchedFields);
	void updateRM_Road_Marking_LinesCSVFromDialogPolyline(const QString& fileName, const Ui::RM_Road_Marking_Lines& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateWA_WallCSVFromDialogPolyline(const QString& fileName, const Ui::WA_Wall& ui, const QStringList& matchedFields, const QString& updatedCoordinates);

	void updateGD_GuardrailsCSVFromDialogPolyline(const QString& fileName, const Ui::GD_Guardrails& ui, const QStringList& matchedFields, const QString& updatedCoordinates);


	void updateBS_Bus_stop_areaCSVFromDialogPolyline(const QString& fileName, const Ui::BS_Bus_stop_area& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateCR_CrossingCSVFromDialogPolyline(const QString& fileName, const Ui::CR_Crossing& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateDI_DitchCSVFromDialogPolyline(const QString& fileName, const Ui::DI_Ditch& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateDL_Duplications_roadsCSVFromDialogPolyline(const QString& fileName, const Ui::DL_Duplications_roads_and_lanes& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateFM_FirmCSVFromDialogPolyline(const QString& fileName, const Ui::FM_Firm& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateID_IslandCSVFromDialogPolyline(const QString& fileName, const Ui::ID_Island& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updatePC_Pedestrian_crossingCSVFromDialogPolyline(const QString& fileName, const Ui::PC_Pedestrian_crossing& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updatePV_SidewalkCSVFromDialogPolyline(const QString& fileName, const Ui::PV_Sidewalk& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateRA_Rest_areaCSVFromDialogPolyline(const QString& fileName, const Ui::RA_Rest_Area& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateRG_Road_marking_AreaCSVFromDialogPolyline(const QString& fileName, const Ui::RG_Road_marking_area& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateSH_ShoulderCSVFromDialogPolyline(const QString& fileName, const Ui::SH_Shoulder& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateSL_SlopeCSVFromDialogPolyline(const QString& fileName, const Ui::SL_Slope& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateTN_TunnelCSVFromDialogPolyline(const QString& fileName, const Ui::TN_Tunnel& ui, const QStringList& matchedFields, const QString& updatedCoordinates);
	void updateUP_UnderpassCSVFromDialogPolyline(const QString& fileName, const Ui::UP_Underpass& ui, const QStringList& matchedFields, const QString& updatedCoordinates);


	void compareAndDeleteRow(const QString& fileName, const QString& X, const QString& Y, const QString& Z);

	void DeleteSelectedPolyline();
	void DeleteModifiedPolyline(const QString& color, const QString& modifiedPolylineKey);
	void Retrieve_Value();
	void appendDeletedRowsToCSV(const QString& fileName, const QString& deletedCSVFile);
	void compareAndDeleteModifiedPolylineRowBasedOnSelectedKey(const QString& fileName, const QString& matchKey);

signals:
	void matchFound(const QStringList& matchedFields);


signals:
	void pickingHub(const ccHObject* entity, const CCVector3& pickedPoint);


protected:

	//! Restarts the edition mode
	void restart(bool reset);

	//! Viewport parameters (used for picking)
	struct SegmentGLParams
	{
		SegmentGLParams() {}
		SegmentGLParams(ccGenericGLDisplay* display, int x, int y);
		ccGLCameraParameters params;
		CCVector2d clickPos;
	};

	//! Oversamples the active 3D polyline
	ccPolyline* polylineOverSampling(unsigned steps) const;

	//! 2D polyline (for the currently edited part)
	ccPolyline* m_polyTip;
	//! 2D polyline vertices
	ccPointCloud* m_polyTipVertices;

	//! 3D polyline
	ccPolyline* m_poly3D;
	//! 3D polyline vertices
	ccPointCloud* m_poly3DVertices;

	ccPointCloud* secondaryVertices = nullptr;
	ccPolyline* secondaryPolyline = nullptr;

	//! Viewport parameters use to draw each segment of the polyline
	std::vector<SegmentGLParams> m_segmentParams;

	//! Current process state
	bool m_done;

	//! Picking hub
	ccPickingHub* m_pickingHub;

	Ui::TracePolyLineDlg* m_ui;

	void onMouseMovedInTunnel(int x, int y, Qt::MouseButtons);

	/*bool findSnapTargetInOtherPolylines(const CCVector3d& pickedPoint, double tolerance, const QString& excludeKey, const QMap<QString, ccPolyline*>& polylinesDataMap, CCVector3d& snappedPoint, QString& snappedKey, int& snappedIndex);*/



	//std::unique_ptr<geos::geom::LineString> removeVertexFromLineString(const geos::geom::LineString* inputLine, int vertexIndexToRemove, const geos::geom::GeometryFactory* factory);
};
