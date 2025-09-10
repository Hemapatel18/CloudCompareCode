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

#include "ccPointPickingGenericInterface.h"
#include <QFile>
#include <fstream>
#include <iostream>     
#include <Windows.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <limits>
#include <cstdint> 
#include <fstream>
#include <string>
#include <iomanip> 
#include <QTextStream>
#include <QDialog>
#include <QFileDialog>
#include <QTextStream>
#include <QList>
#include <QStringList>
#include <QDebug>
#include <QElapsedTimer>
#include <QPushButton>
#include <QMouseEvent>
#include <windows.h> 
#include <QDateTime>
#include <QThread>

//Local
#include "mainwindow.h"
#include "db_tree/ccDBRoot.h"

//common
#include <ccPickingHub.h>
#include <ccGenericPointCloud.h>
#include "ccPolyline.h"

//qCC_db
#include <ccLog.h>
#include <cmath>
#include <iomanip>
#include <ccPointCloud.h>
#include <cc2DLabel.h>
#include "ccColorTypes.h"
#include <QColor>
#include "ccApplicationBase.h"
#include <ccColorScalesManager.h>
#include <ccScalarField.h>


//qCCC_gl
#include <ccGLWindowInterface.h>
#include <ccHObject.h>
#include <ccHObjectCaster.h>
#include "ccMainAppInterface.h"
#include <AsciiFilter.h>
#include <qcolordialog.h>
#include <ccSensorComputeDistancesDlg.h>
#include <ccScaleDlg.h>
#include "ccSphere.h"
#include <ccBox.h>
#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <exception>
#include <qdesktopservices.h>
#include <ccReservedIDs.h>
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
#include <ccColorScaleSelector.h>
#include <qcache.h>
#include <ccPointPropertiesDlg.h>
#include <qmessagebox.h>

ccPointPickingGenericInterface::ccPointPickingGenericInterface(ccPickingHub* pickingHub, QWidget* parent/*=nullptr*/)
	: ccOverlayDialog(parent)
	, m_clickedEntity(nullptr)
	, m_pickingHub(pickingHub)
{
	/*assert(m_pickingHub);*/
	connect(this, &ccPointPickingGenericInterface::matchFound, this, &ccPointPickingGenericInterface::handleMatchFound);
}

bool ccPointPickingGenericInterface::linkWith(ccGLWindowInterface* win)
{
	if (win == m_associatedWin)
	{
		//nothing to do
		return false;
	}
	ccGLWindowInterface* oldWin = m_associatedWin;

	//just in case
	if (m_pickingHub)
	{
		m_pickingHub->removeListener(this);
	}

	if (!ccOverlayDialog::linkWith(win))
	{
		return false;
	}

	//if the dialog is already linked to a window, we must disconnect the 'point picked' signal
	if (oldWin)
	{
		oldWin->signalEmitter()->disconnect(this);
	}

	return true;
}

bool ccPointPickingGenericInterface::start()
{
	if (!m_pickingHub)
	{
		ccLog::Error("[Point picking] No associated display!");
		return false;
	}

	//activate "point picking mode" in associated GL window
	if (!m_pickingHub->addListener(this, true, true, ccGLWindowInterface::POINT_PICKING))
	{
		ccLog::Error("Picking mechanism already in use. Close the tool using it first.");
		return false;
	}

	//the user must not close this window!
	m_associatedWin->setUnclosable(true);
	m_associatedWin->redraw(true, false);

	ccOverlayDialog::start();

	return true;
}

void ccPointPickingGenericInterface::stop(bool state)
{
	if (m_pickingHub)
	{
		//deactivate "point picking mode" in all GL windows
		m_pickingHub->removeListener(this);

		if ( m_associatedWin != nullptr )
		{
			m_associatedWin->setUnclosable(false);
			m_associatedWin->redraw(true, false);
		}
	}

	ccOverlayDialog::stop(state);
}

QMap<QString, QList<QMap<QString, QString>>> parseData(QString filePath)
{
	QMap<QString, QList<QMap<QString, QString>>> conditionMap;
	QFile file(filePath);

	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		ccLog::Error("Failed to open condition_data.txt");
		return conditionMap;
	}

	QTextStream in(&file);
	QString currentCategory;
	QMap<QString, QString> currentEntry;

	while (!in.atEnd()) {
		QString line = in.readLine().trimmed();

		// Detecting a new condition category
		if (line.startsWith("-")) {
			if (!currentEntry.isEmpty()) {
				conditionMap[currentCategory].append(currentEntry);
				currentEntry.clear();
			}
			QStringList parts = line.split("->");
			if (parts.size() == 2) {
				currentCategory = parts[0].mid(1).trimmed(); // Remove "-"
				currentEntry[parts[0].mid(1).trimmed()] = parts[1].trimmed();
			}
		}
		else if (line.startsWith("@")) {
			QStringList parts = line.split("->");
			if (parts.size() == 2) {
				currentEntry[parts[0].mid(1).trimmed()] = parts[1].trimmed();
			}
		}
	}

	// Append the last entry if not empty
	if (!currentEntry.isEmpty()) {
		conditionMap[currentCategory].append(currentEntry);
	}

	file.close();
	return conditionMap;
}


void ccPointPickingGenericInterface::onItemPicked(const PickedItem& pi)
{
	if (m_processing && pi.entity)
	{
		m_clickedEntity = pi.entity;

		if (auto cloud = dynamic_cast<ccPointCloud*>(pi.entity))
		{
			cloudpoint1 = cloud;


			scale = cloudpoint1->getGlobalShift();

			scaleX = scale.x; // Directly access the raw value
			scaleY = scale.y;
			scaleZ = scale.z;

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

			ccLog::Print(QString("Global Scale - X: %1, Y: %2, Z: %3")
				.arg(scaleX, 0, 'g', 16) // Use 'g' for general formatting and maximum precision
				.arg(scaleY, 0, 'g', 16)
				.arg(scaleZ, 0, 'g', 16));

			ccLog::Print(QString("value inside the cloudpoint1 %1").arg(cloudpoint1->getName()));

			if (pi.itemIndex >= 0 && pi.itemIndex < cloud->size())
			{
				const CCVector3* point = cloud->getPoint(pi.itemIndex);
				CCVector3 P = *point;

				bool showAbsolute = true;
				CCVector3d Pd = (showAbsolute ? cloud->toGlobal3d(P) : CCVector3d(P.x, P.y, P.z));

				double pointX = point->x;
				double pointY = point->y;
				double pointZ = point->z;
				m_clickedPointIndex = pi.itemIndex;
				double GpointX = Pd.x;
				double GpointY = Pd.y;
				double GpointZ = Pd.z;

				formattedPoint = QString("%1,%2,%3").arg(GpointX, 0, 'f', 6).arg(GpointY, 0, 'f', 6).arg(GpointZ, 0, 'f', 6);

				itemList.clear();
				// Open a file dialog to select the CSV file
				QString fileName = "C:\\Required\\MicrostationDB_Madrid.txt";
				QString conditionFile = "C:\\Required\\condition_data.txt";

				if (fileName.isEmpty())
				{
					ccLog::Print("No file selected.");
					return;
				}

				ccLog::Print(QString("Selected file: %1").arg(fileName));

				// Open the selected file
				QFile file(fileName);
				if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
				{
					ccLog::Error("Failed to open the file.");
					return;
				}

				QTextStream in(&file);
				while (!in.atEnd())
				{
					QString line = in.readLine().trimmed();
					if (line.startsWith("-"))
					{
						currentCategory = line.mid(1).trimmed();
						categoryMap[currentCategory] = QStringList();
						valueConditionMap[currentCategory] = QMap<QString, QString>();

					}
					else if (!currentCategory.isEmpty())
					{
						QString value = line.trimmed();
						if (value.isEmpty())
						{
							continue;
						}
						QString condition = "";
						if (value.contains("@"))
						{
							QStringList parts = line.split("@");
							if (parts.size() == 2)
							{
								value = parts[0].trimmed();
								condition = parts[1].trimmed();
								/*valueConditionMap[currentCategory][value] = condition;*/
							}
						}

						categoryMap[currentCategory].append(value);
						if (!condition.isEmpty())
						{
							valueConditionMap[currentCategory][value] = condition;
							//ccLog::Print(QString("Mapping [%1] -> Condition [%2] in category [%3]").arg(value, condition, currentCategory));

						}

					}
				}

				file.close();
				conditionMap = parseData(conditionFile);

				// Print the mapped data
				for (const QStringList& row : itemList)
				{
					QString rowString = row.join(", ");
					//ccLog::Print(QString("%1").arg(rowString));
				}
				if (reference_point)
				{
					ccLog::Print("refrenceeeeeeeeeeeeeeeeeee point");

					ErrorFinding("reference point @@ 1");
					const float buffer = 0.1f;
					ErrorFinding("reference point ###########1");
					bool matchFound = false;
					QString filename;
					double matchedX;
					double matchedY;
					double matchedZ;

					ccLog::Print(QString("$$ Reference picked point $$ X: %1, Y: %2, Z: %3")
						.arg(GpointX)
						.arg(GpointY)
						.arg(GpointZ));

					ErrorFinding("reference point ###########2");
					for (unsigned i = 0; i < Temporary_cloud_data->size(); ++i)
					{
						const CCVector3& pt = *Temporary_cloud_data->getPoint(i);

						ErrorFinding("reference point ###########3");
						if (std::abs(pt.x - pointX) <= buffer &&
							std::abs(pt.y - pointY) <= buffer &&
							std::abs(pt.z - pointZ) <= buffer)
						{
							matchedX = pt.x;
							matchedY = pt.y;
							matchedZ = pt.z;

							ccLog::Print(QString("Calling compareSphereWithCSV with values X: %1, Y: %2, Z: %3")
								.arg(matchedX)
								.arg(matchedY)
								.arg(matchedZ));

							ErrorFinding("reference point ###########4");
							ccColor::Rgba linecolor = Temporary_cloud_data->getPointColor(i);

							if (linecolor.r == 0 && linecolor.g == 0 && linecolor.b == 255) {
								filename = "VL_Vertical_reflector.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud1;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud1;
								bVertical_reflector = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 127 && linecolor.b == 0) {
								filename = "MS_Milestones.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud2;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud2;
								bMilestones = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 255 && linecolor.b == 0) {
								filename = "AC_Access.csv";

								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud3;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud3;
								bAccess = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 204 && linecolor.b == 153) {
								filename = "EP_Extra_paved_area.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud4;
									Original_Data_Cloud1 = false;
								}
								
								//Original_cloud_data = intersectionCloud4;
								bExtra_paved_area = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 0 && linecolor.b == 0) {
								filename = "DS_Downspout.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud5;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud5;
								bDownspout = true;
							}
							else if (linecolor.r == 0 && linecolor.g == 255 && linecolor.b == 255)
							{
								filename = "HP_Horizontal_reflector_point.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud6;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud6;
								bHorizontal_reflector_point = true;
							}
							else if((linecolor.r == 0 && linecolor.g == 255 && linecolor.b == 0) || (linecolor.r == 255 && linecolor.g == 255 && linecolor.b == 255))
							{
								filename = "VS_Vertical_Signs.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud7;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud18;
								bVertical_Signs = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 0 && linecolor.b == 255) {
								filename = "IS_Intersections.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud8;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud7;
								bIntersections = true;
							}
							else if (linecolor.r == 127 && linecolor.g == 127 && linecolor.b == 127) {
								filename = "LG_Traffic_lighting.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud9;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud8;
								bLighting = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 187 && linecolor.b == 252) {
								filename = "LK_Links.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud10;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud9;
								bLinks = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 0 && linecolor.b == 127) {
								filename = "OP_Overpass.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud11;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud10;
								bOverpass = true;
							}
							else if (linecolor.r == 153 && linecolor.g == 153 && linecolor.b == 0) {
								filename = "RC_Railway_crossing.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud12;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud11;
								bRailway_crossing = true;
							}
							else if (linecolor.r == 170 && linecolor.g == 0 && linecolor.b == 255) {
								filename = "RD_Roundabout.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud13;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud12;
								bRoundabout = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 85 && linecolor.b == 127) {
								filename = "RP_Road_marking_point.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud14;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud13;
								bRoad_marking_point = true;
							}
							else if (linecolor.r == 173 && linecolor.g == 115 && linecolor.b == 173) {
								filename = "SS_Sign_support.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud15;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud14;
								bSign_support = true;
							}
							else if (linecolor.r == 170 && linecolor.g == 255 && linecolor.b == 0) {
								filename = "TC_Traffic_calming_elements.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud16;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud15;
								bTraffic_calming_elements = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 190 && linecolor.b == 127) {
								filename = "TL_Traffic_lights.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud17;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud16;
								bTraffic_lights = true;
							}
							else if (linecolor.r == 150 && linecolor.g == 220 && linecolor.b == 255) {
								filename = "VM_Variable_message_panel.csv";
								if (!Original_Data_Cloud1)
								{
									Original_cloud_data = intersectionCloud18;
									Original_Data_Cloud1 = false;
								}
								//Original_cloud_data = intersectionCloud17;
								bVariable_message_panel = true;
							}

							ccLog::Print(QString("Matched point at index %1 with color (R: %2, G: %3, B: %4)")
								.arg(i)
								.arg(linecolor.r)
								.arg(linecolor.g)
								.arg(linecolor.b));

							matchFound = true;
							break;
						}

						else
						{
							ccLog::Print("No point values matched to triiger the infromation");
						}
					}
					ErrorFinding("reference point @@ 2");
					ccLog::Print(matchFound ? "Match found, proceeding to compare." : "No match found @.");

					if (matchFound)
					{

						ccLog::Print(QString("%1  %2  %3").arg(scaleX).arg(scaleY).arg(scaleZ));
						QString X = QString::number(matchedX - scaleX, 'f', 2);
						QString Y = QString::number(matchedY - scaleY, 'f', 2);
						QString Z = QString::number(matchedZ - scaleZ, 'f', 2);

						ccLog::Print(QString("Calling compareSphereWithCSV with values X: %1, Y: %2, Z: %3, File: %4")
							.arg(X)
							.arg(Y)
							.arg(Z)
							.arg(filename));

						/*distance1 = 0;
						distance2 = 0;
						distance3 = 0;*/
						ErrorFinding("reference point @@ 33");
						compareSphereWithCSV(filename, X, Y, Z);
					}
					ErrorFinding("reference point @@ 44");
				}
				else if (bAccess)
				{
					ccLog::Print("Entered into bAccess");
					original = false;
					
					m_active_bool = "bAccess";

					QDialog AC_Access;
					Ui::AC_Access AC_AccessUi{};
					AC_AccessUi.setupUi(&AC_Access);

					AC_AccessUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					AC_AccessUi.lineEdit_4->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
						{"AC_Type",AC_AccessUi.comboBox},
						{"AC_Margin",AC_AccessUi.comboBox_2},
						
					};
					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();
					
						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{
								
								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}
							
						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}

					QObject::connect(AC_AccessUi.okbutton, &QPushButton::clicked, [=, &AC_Access]()
						{
							QStringList dataToWrite = {
								sanitizeText(AC_AccessUi.lineEdit_2->text()),
								sanitizeText(AC_AccessUi.lineEdit->text()),
								AC_AccessUi.comboBox->currentText(),
								AC_AccessUi.comboBox_2->currentText(),
								sanitizeText(AC_AccessUi.lineEdit_3->text()),
								sanitizeText(AC_AccessUi.lineEdit_4->text()),
								
							};

							if (dataToWrite.size() != 6)
							{
								ccLog::Error(QString("Invalid column count: Expected 6, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "AC_Access.csv";
							/*QString fileName =  "AC_Access.csv";*/
							QFile file(fileName);
							/*bool Header = false;*/

						/*	if (!file.exists())
							{
								Header = true;
							}
							else if (file.open(QIODevice::ReadOnly | QIODevice::Text))
							{
								Header = file.size() == 0;
								file.close();
							}*/


							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to AC_Access CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open AC_Access CSV file for writing.");
							}

							QString intersectionCloudName = "AC_Access";
							intersectionCloud3 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() ==intersectionCloudName)
								{
									intersectionCloud3 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud3)
							{
								intersectionCloud3 = new ccPointCloud();
								intersectionCloud3->setName(intersectionCloudName);
								intersectionCloud3->setGlobalShift(scale);

								if (!intersectionCloud3->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for AC_Access cloud.");
									delete intersectionCloud3;
									return;
								}

								intersectionCloud3->resizeTheRGBTable();
								intersectionCloud3->showColors(true);
								intersectionCloud3->setPointSize(16);


								MainWindow::TheInstance()->addToDB(intersectionCloud3);
								/*m_associatedWin->addToOwnDB(intersectionCloud3, false);*/
								Original_cloud_data = intersectionCloud3;
							}

							if (!intersectionCloud3->reserve(intersectionCloud3->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in AC_Access cloud.");
								return;
							}

							intersectionCloud3->addPoint(P);
							intersectionCloud3->resizeTheRGBTable();
							intersectionCloud3->setPointColor(intersectionCloud3->size() - 1, ccColor::Rgb(255, 255, 0)); // yellow
							Original_cloud_data = intersectionCloud3;
							Reference_Original_cloud_data = intersectionCloud3;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(255, 255, 0)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
								m_associatedWin->refresh();
							}

							AC_Access.accept();
							Original_Data_Cloud1 = true;
							
							countRowsInCSV("AC_Access.csv", Assert_Count, false, false, false);

						});

					QObject::connect(AC_AccessUi.cancelButton, &QPushButton::clicked, &AC_Access, &QDialog::reject);

					QObject::connect(AC_AccessUi.CopyButton, &QPushButton::clicked, [=, &AC_Access]()
						{
							m_copiedValues_1.clear();
							m_copiedValues_1 << AC_AccessUi.lineEdit->text();
							m_copiedValues_1 << AC_AccessUi.comboBox->currentText();
							m_copiedValues_1 << AC_AccessUi.comboBox_2->currentText();
							m_copiedValues_1 << AC_AccessUi.lineEdit_3->text();

							QString copiedText = m_copiedValues_1.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(AC_AccessUi.PasteButton, &QPushButton::clicked, [=, &AC_Access]()
						{
							QLineEdit* lineEdit = AC_AccessUi.lineEdit;
							QLineEdit* lineEdit3 = AC_AccessUi.lineEdit_3;

							QComboBox* comboBox = AC_AccessUi.comboBox;
							QComboBox* comboBox2 = AC_AccessUi.comboBox_2;

							if (m_copiedValues_1.size() < 4) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_1[0]); // lineEdit_2
							comboBox->setCurrentText(m_copiedValues_1[1]); // comboBox
							comboBox2->setCurrentText(m_copiedValues_1[2]); // comboBox_2
							lineEdit3->setText(m_copiedValues_1[3]); // lineEdit_3

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_1.join(","));

						});

					AC_Access.exec();
				}
				else if (bExtra_paved_area)
				{
					ccLog::Print("Entered into bExtra_paved_area");
					original = false;
					m_active_bool = "bExtra_paved_area";

					QDialog EP_Extra_paved_area;
					Ui::EP_Extra_paved_area EP_Extra_paved_areaUi{};
					EP_Extra_paved_areaUi.setupUi(&EP_Extra_paved_area);

					EP_Extra_paved_areaUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					EP_Extra_paved_areaUi.lineEdit_5->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
						{"EP_Description",EP_Extra_paved_areaUi.comboBox},
						{"EP_Margin",EP_Extra_paved_areaUi.comboBox_2},

					};

					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{

								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}

					QObject::connect(EP_Extra_paved_areaUi.okbutton, &QPushButton::clicked, [=, &EP_Extra_paved_area]()
						{
							QStringList dataToWrite = {
								sanitizeText(EP_Extra_paved_areaUi.lineEdit_2->text()),
								sanitizeText(EP_Extra_paved_areaUi.lineEdit->text()),
								EP_Extra_paved_areaUi.comboBox->currentText(),
								EP_Extra_paved_areaUi.comboBox_2->currentText(),
								sanitizeText(EP_Extra_paved_areaUi.lineEdit_3->text()),
								sanitizeText(EP_Extra_paved_areaUi.lineEdit_5->text()),

							};

							if (dataToWrite.size() != 6)
							{
								ccLog::Error(QString("Invalid column count: Expected 6, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "EP_Extra_paved_area.csv";
							/*QString fileName = "EP_Extra_paved_area.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to EP_Extra_paved_area CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open EP_Extra_paved_area CSV file for writing.");
							}

							QString intersectionCloudName = "EP_Extra_paved_area";
							intersectionCloud4 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud4 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud4)
							{
								intersectionCloud4 = new ccPointCloud();
								intersectionCloud4->setName(intersectionCloudName);
								intersectionCloud4->setGlobalShift(scale);

								if (!intersectionCloud4->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for Extra_paved_area cloud.");
									delete intersectionCloud4;
									return;
								}

								intersectionCloud4->resizeTheRGBTable();
								intersectionCloud4->showColors(true);
								intersectionCloud4->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud4);
								/*m_associatedWin->addToOwnDB(intersectionCloud4, false);*/
								Original_cloud_data = intersectionCloud4;
							}

							if (!intersectionCloud4->reserve(intersectionCloud4->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in EP_Extra_paved_area cloud.");
								return;
							}

							intersectionCloud4->addPoint(P);
							intersectionCloud4->resizeTheRGBTable();
							intersectionCloud4->setPointColor(intersectionCloud4->size() - 1, ccColor::Rgb(255, 204, 153)); // white
							Original_cloud_data = intersectionCloud4;
							Reference_Original_cloud_data = intersectionCloud4;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(255, 204, 153)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							EP_Extra_paved_area.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("EP_Extra_paved_area.csv", Assert_Count, false, false, false);

						});

					QObject::connect(EP_Extra_paved_areaUi.cancelButton, &QPushButton::clicked, &EP_Extra_paved_area, &QDialog::reject);

					QObject::connect(EP_Extra_paved_areaUi.CopyButton, &QPushButton::clicked, [=, &EP_Extra_paved_area]()
						{
							m_copiedValues_2.clear();

							m_copiedValues_2 << EP_Extra_paved_areaUi.lineEdit->text();
							m_copiedValues_2 << EP_Extra_paved_areaUi.comboBox->currentText();
							m_copiedValues_2 << EP_Extra_paved_areaUi.comboBox_2->currentText();
							m_copiedValues_2 << EP_Extra_paved_areaUi.lineEdit_3->text();

							QString copiedText = m_copiedValues_2.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(EP_Extra_paved_areaUi.PasteButton, &QPushButton::clicked, [=, &EP_Extra_paved_area]()
						{
							QLineEdit* lineEdit = EP_Extra_paved_areaUi.lineEdit;
							QLineEdit* lineEdit3 = EP_Extra_paved_areaUi.lineEdit_3;

							QComboBox* comboBox = EP_Extra_paved_areaUi.comboBox;
							QComboBox* comboBox2 = EP_Extra_paved_areaUi.comboBox_2;

							if (m_copiedValues_2.size() < 4) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_2[0]); // lineEdit_2
							comboBox->setCurrentText(m_copiedValues_2[1]); // comboBox
							comboBox2->setCurrentText(m_copiedValues_2[2]); // comboBox_2
							lineEdit3->setText(m_copiedValues_2[3]); // lineEdit_3

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_2.join(","));

						});

					EP_Extra_paved_area.exec();
				}
				else if (bDownspout)
				{
					ccLog::Print("Entered into bDownspout");
					original = false;
					m_active_bool = "bDownspout";

					QDialog DS_Downspout;
					Ui::DS_Downspout DS_DownspoutUi{};
					DS_DownspoutUi.setupUi(&DS_Downspout);

					DS_DownspoutUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					DS_DownspoutUi.lineEdit_4->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
						{"DS_Margin",DS_DownspoutUi.comboBox}
					};

					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{

								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}


					QObject::connect(DS_DownspoutUi.okbutton, &QPushButton::clicked, [=, &DS_Downspout]()
						{
							QStringList dataToWrite = {
								sanitizeText(DS_DownspoutUi.lineEdit_2->text()),
								sanitizeText(DS_DownspoutUi.lineEdit->text()),
								DS_DownspoutUi.comboBox->currentText(),
								sanitizeText(DS_DownspoutUi.lineEdit_3->text()),
								sanitizeText(DS_DownspoutUi.lineEdit_4->text()),

							};

							if (dataToWrite.size() != 5)
							{
								ccLog::Error(QString("Invalid column count: Expected 5, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "DS_Downspout.csv";
							/*QString fileName = "DS_Downspout.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to DS_Downspout CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open DS_Downspout CSV file for writing.");
							}

							QString intersectionCloudName = "DS_Downspout";
							intersectionCloud5 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud5 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud5)
							{
								intersectionCloud5 = new ccPointCloud();
								intersectionCloud5->setName(intersectionCloudName);
								intersectionCloud5->setGlobalShift(scale);

								if (!intersectionCloud5->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for DS_Downspout cloud.");
									delete intersectionCloud5;
									return;
								}

								intersectionCloud5->resizeTheRGBTable();
								intersectionCloud5->showColors(true);
								intersectionCloud5->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud5);
								/*m_associatedWin->addToOwnDB(intersectionCloud5, false);*/
								Original_cloud_data = intersectionCloud5;
							}

							if (!intersectionCloud5->reserve(intersectionCloud5->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in DS_Downspout cloud.");
								return;
							}

							intersectionCloud5->addPoint(P);
							intersectionCloud5->resizeTheRGBTable();
							intersectionCloud5->setPointColor(intersectionCloud5->size() - 1, ccColor::Rgb(255, 0, 0)); // blue
							Original_cloud_data = intersectionCloud5;
							Reference_Original_cloud_data = intersectionCloud5;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(255, 0, 0)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							DS_Downspout.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("DS_Downspout.csv", Assert_Count, false, false, false);

						});

					QObject::connect(DS_DownspoutUi.cancelButton, &QPushButton::clicked, &DS_Downspout, &QDialog::reject);

					QObject::connect(DS_DownspoutUi.CopyButton, &QPushButton::clicked, [=, &DS_Downspout]()
						{
							m_copiedValues_3.clear();

							m_copiedValues_3 << DS_DownspoutUi.lineEdit->text();
							m_copiedValues_3 << DS_DownspoutUi.comboBox->currentText();
							m_copiedValues_3 << DS_DownspoutUi.lineEdit_3->text();

							QString copiedText = m_copiedValues_3.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(DS_DownspoutUi.PasteButton, &QPushButton::clicked, [=, &DS_Downspout]()
						{
							QLineEdit* lineEdit = DS_DownspoutUi.lineEdit;
							QLineEdit* lineEdit3 = DS_DownspoutUi.lineEdit_3;

							QComboBox* comboBox = DS_DownspoutUi.comboBox;
							

							if (m_copiedValues_3.size() < 3) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_3[0]); // lineEdit_2
							comboBox->setCurrentText(m_copiedValues_3[1]); // comboBox
							lineEdit3->setText(m_copiedValues_3[2]); // lineEdit_3

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_3.join(","));

						});

					DS_Downspout.exec();
				}
				else if (bHorizontal_reflector_point)
				{
					ccLog::Print("Entered into bHorizontal_reflector_point");
					original = false;
					m_active_bool = "bHorizontal_reflector_point";

					QDialog HP_Horizontal_reflector_point;
					Ui::HP_Horizontal_reflector_point HP_Horizontal_reflector_pointUi{};
					HP_Horizontal_reflector_pointUi.setupUi(&HP_Horizontal_reflector_point);

					HP_Horizontal_reflector_pointUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					HP_Horizontal_reflector_pointUi.lineEdit_4->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
						{"HP_Margin",HP_Horizontal_reflector_pointUi.comboBox},
						{"HP_Type",HP_Horizontal_reflector_pointUi.comboBox_2}
					};

					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{

								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}

					QObject::connect(HP_Horizontal_reflector_pointUi.okbutton, &QPushButton::clicked, [=, &HP_Horizontal_reflector_point]()
						{
							QStringList dataToWrite = {
								sanitizeText(HP_Horizontal_reflector_pointUi.lineEdit_2->text()),
								sanitizeText(HP_Horizontal_reflector_pointUi.lineEdit->text()),
								HP_Horizontal_reflector_pointUi.comboBox->currentText(),
								HP_Horizontal_reflector_pointUi.comboBox_2->currentText(),
								sanitizeText(HP_Horizontal_reflector_pointUi.lineEdit_3->text()),
								sanitizeText(HP_Horizontal_reflector_pointUi.lineEdit_4->text()),

							};

							if (dataToWrite.size() != 6)
							{
								ccLog::Error(QString("Invalid column count: Expected 6, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "HP_Horizontal_reflector_point.csv";
							/*QString fileName = "HP_Horizontal_reflector_point.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to HP_Horizontal_reflector_point CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open HP_Horizontal_reflector_point CSV file for writing.");
							}

							QString intersectionCloudName = "HP_Horizontal_reflector_point";
							intersectionCloud6 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud6 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud6)
							{
								intersectionCloud6 = new ccPointCloud();
								intersectionCloud6->setName(intersectionCloudName);
								intersectionCloud6->setGlobalShift(scale);

								if (!intersectionCloud6->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for HP_Horizontal_reflector_point cloud.");
									delete intersectionCloud6;
									return;
								}

								intersectionCloud6->resizeTheRGBTable();
								intersectionCloud6->showColors(true);
								intersectionCloud6->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud6);
								/*m_associatedWin->addToOwnDB(intersectionCloud6, false);*/
								Original_cloud_data = intersectionCloud6;
							}

							if (!intersectionCloud6->reserve(intersectionCloud6->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in HP_Horizontal_reflector_point cloud.");
								return;
							}

							intersectionCloud6->addPoint(P);
							intersectionCloud6->resizeTheRGBTable();
							intersectionCloud6->setPointColor(intersectionCloud6->size() - 1, ccColor::Rgb(0, 255, 255)); // blue
							Original_cloud_data = intersectionCloud6;
							Reference_Original_cloud_data = intersectionCloud6;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(0, 255, 255)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							HP_Horizontal_reflector_point.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("HP_Horizontal_reflector_point.csv", Assert_Count, false, false, false);

						});

					QObject::connect(HP_Horizontal_reflector_pointUi.cancelButton, &QPushButton::clicked, &HP_Horizontal_reflector_point, &QDialog::reject);

					QObject::connect(HP_Horizontal_reflector_pointUi.CopyButton, &QPushButton::clicked, [=, &HP_Horizontal_reflector_point]()
						{
							m_copiedValues_4.clear();

							m_copiedValues_4 << HP_Horizontal_reflector_pointUi.lineEdit->text();
							m_copiedValues_4 << HP_Horizontal_reflector_pointUi.comboBox->currentText();
							m_copiedValues_4 << HP_Horizontal_reflector_pointUi.comboBox_2->currentText();
							m_copiedValues_4 << HP_Horizontal_reflector_pointUi.lineEdit_3->text();

							QString copiedText = m_copiedValues_4.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(HP_Horizontal_reflector_pointUi.PasteButton, &QPushButton::clicked, [=, &HP_Horizontal_reflector_point]()
						{
							QLineEdit* lineEdit = HP_Horizontal_reflector_pointUi.lineEdit;
							QLineEdit* lineEdit3 = HP_Horizontal_reflector_pointUi.lineEdit_3;

							QComboBox* comboBox = HP_Horizontal_reflector_pointUi.comboBox;
							QComboBox* comboBox2 = HP_Horizontal_reflector_pointUi.comboBox_2;

							if (m_copiedValues_4.size() < 4) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							comboBox->setCurrentText(m_copiedValues_4[1]); // comboBox
							comboBox2->setCurrentText(m_copiedValues_4[2]); // comboBox_2
							lineEdit3->setText(m_copiedValues_4[3]); // lineEdit_3

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_4.join(","));

						});

					HP_Horizontal_reflector_point.exec();

					}
				else if (bIntersections)
				{
					ccLog::Print("Entered into bIntersections");
					original = false;
					m_active_bool = "bIntersections";

					QDialog IS_Intersections;
					Ui::IS_Intersections IS_IntersectionsUi{};
					IS_IntersectionsUi.setupUi(&IS_Intersections);

					IS_IntersectionsUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					IS_IntersectionsUi.lineEdit_5->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
						{"IS_Description",IS_IntersectionsUi.comboBox},
						{"IS_Margin",IS_IntersectionsUi.comboBox_2},

					};

					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{

								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}

					QObject::connect(IS_IntersectionsUi.okbutton, &QPushButton::clicked, [=, &IS_Intersections]()
						{
							QStringList dataToWrite = {
								sanitizeText(IS_IntersectionsUi.lineEdit_2->text()),
								sanitizeText(IS_IntersectionsUi.lineEdit->text()),
								IS_IntersectionsUi.comboBox->currentText(),
								IS_IntersectionsUi.comboBox_2->currentText(),
								sanitizeText(IS_IntersectionsUi.lineEdit_3->text()),
								sanitizeText(IS_IntersectionsUi.lineEdit_4->text()),
								sanitizeText(IS_IntersectionsUi.lineEdit_5->text()),

							};

							if (dataToWrite.size() != 7)
							{
								ccLog::Error(QString("Invalid column count: Expected 7, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "IS_Intersections.csv";
							/*QString fileName = "IS_Intersections.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to IS_Intersections CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open IS_Intersections CSV file for writing.");
							}

							QString intersectionCloudName = "IS_Intersections";
							intersectionCloud8 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud8 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud8)
							{
								intersectionCloud8 = new ccPointCloud();
								intersectionCloud8->setName(intersectionCloudName);
								intersectionCloud8->setGlobalShift(scale);

								if (!intersectionCloud8->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for IS_Intersections cloud.");
									delete intersectionCloud8;
									return;
								}

								intersectionCloud8->resizeTheRGBTable();
								intersectionCloud8->showColors(true);
								intersectionCloud8->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud8);
								/*m_associatedWin->addToOwnDB(intersectionCloud8, false);*/
								Original_cloud_data = intersectionCloud8;
							}

							if (!intersectionCloud8->reserve(intersectionCloud8->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in IS_Intersections cloud.");
								return;
							}

							intersectionCloud8->addPoint(P);
							intersectionCloud8->resizeTheRGBTable();
							intersectionCloud8->setPointColor(intersectionCloud8->size() - 1, ccColor::Rgb(255, 0, 255)); // blue
							Original_cloud_data = intersectionCloud8;
							Reference_Original_cloud_data = intersectionCloud8;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(255, 0, 255)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							IS_Intersections.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("IS_Intersections.csv", Assert_Count, false, false, false);

						});

					QObject::connect(IS_IntersectionsUi.cancelButton, &QPushButton::clicked, &IS_Intersections, &QDialog::reject);

					QObject::connect(IS_IntersectionsUi.CopyButton, &QPushButton::clicked, [=, &IS_Intersections]()
						{
							m_copiedValues_5.clear();

							m_copiedValues_5 << IS_IntersectionsUi.lineEdit->text();
							m_copiedValues_5 << IS_IntersectionsUi.comboBox->currentText();
							m_copiedValues_5 << IS_IntersectionsUi.comboBox_2->currentText();
							m_copiedValues_5 << IS_IntersectionsUi.lineEdit_3->text();
							m_copiedValues_5 << IS_IntersectionsUi.lineEdit_4->text();

							QString copiedText = m_copiedValues_5.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(IS_IntersectionsUi.PasteButton, &QPushButton::clicked, [=, &IS_Intersections]()
						{
							QLineEdit* lineEdit = IS_IntersectionsUi.lineEdit;
							QLineEdit* lineEdit3 = IS_IntersectionsUi.lineEdit_3;
							QLineEdit* lineEdit4 = IS_IntersectionsUi.lineEdit_4;
							QComboBox* comboBox = IS_IntersectionsUi.comboBox;
							QComboBox* comboBox2 = IS_IntersectionsUi.comboBox_2;

							if (m_copiedValues_5.size() < 5) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_5[0]); // lineEdit_2
							comboBox->setCurrentText(m_copiedValues_5[1]); // comboBox
							comboBox2->setCurrentText(m_copiedValues_5[2]); // comboBox_2
							lineEdit3->setText(m_copiedValues_5[3]); // lineEdit_3
							lineEdit4->setText(m_copiedValues_5[4]);

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_5.join(","));

						});

					IS_Intersections.exec();

					}
				else if (bLighting)
				{
					ccLog::Print("Entered into bLighting");
					original = false;
					m_active_bool = "bLighting";

					QDialog LT_Lighting;
					Ui::LT_Lighting LT_LightingUi{};
					LT_LightingUi.setupUi(&LT_Lighting);

					LT_LightingUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					LT_LightingUi.lineEdit_5->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
						{"LG_Type",LT_LightingUi.comboBox_3},
						{"LG_Description",LT_LightingUi.comboBox},
						{"LG_Margin",LT_LightingUi.comboBox_2},

					};

					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{
								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}

					connect(LT_LightingUi.comboBox_3, &QComboBox::currentTextChanged, [&](const QString& selectedType)
						{
							QString currentSection;
							LT_LightingUi.comboBox->clear();

							QFile file("C:\\Required\\MicrostationDB_Madrid.txt");

							if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
							{
								ccLog::Error("Unable to open MicrostationDB_Madrid text file.");
								return;
							}
							QTextStream in(&file);
							while (!in.atEnd())
							{
								QString line = in.readLine().trimmed();

								if (line.startsWith('-'))
								{
									currentSection = line;
								}
								else if ((currentSection == "-LT_Description" && selectedType == "Lighting") ||
									(currentSection == "-TL_Description" && selectedType == "Traffic_lights"))
								{
									LT_LightingUi.comboBox->addItem(line);
								}
							}
						});

					QObject::connect(LT_LightingUi.okbutton, &QPushButton::clicked, [=, &LT_Lighting]()
						{
							QStringList dataToWrite = {
								sanitizeText(LT_LightingUi.lineEdit_2->text()),
								sanitizeText(LT_LightingUi.lineEdit->text()),
								LT_LightingUi.comboBox_3->currentText(),
								LT_LightingUi.comboBox->currentText(),
								LT_LightingUi.comboBox_2->currentText(),
								sanitizeText(LT_LightingUi.lineEdit_3->text()),
								sanitizeText(LT_LightingUi.lineEdit_4->text()),
								sanitizeText(LT_LightingUi.lineEdit_5->text()),

							};

							if (dataToWrite.size() != 8)
							{
								ccLog::Error(QString("Invalid column count: Expected 8, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "LG_Traffic_lighting.csv";
							/*QString fileName = "LT_Lighting.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to LG_Traffic_lighting CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open LG_Traffic_lighting CSV file for writing.");
							}

							QString intersectionCloudName = "LT_Lighting";
							intersectionCloud9 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud9 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud9)
							{
								intersectionCloud9 = new ccPointCloud();
								intersectionCloud9->setName(intersectionCloudName);
								intersectionCloud9->setGlobalShift(scale);

								if (!intersectionCloud9->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for LT_Lighting cloud.");
									delete intersectionCloud9;
									return;
								}

								intersectionCloud9->resizeTheRGBTable();
								intersectionCloud9->showColors(true);
								intersectionCloud9->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud9);
								/*m_associatedWin->addToOwnDB(intersectionCloud9, false);*/
								Original_cloud_data = intersectionCloud9;
							}

							if (!intersectionCloud9->reserve(intersectionCloud9->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in LT_Lighting cloud.");
								return;
							}

							intersectionCloud9->addPoint(P);
							intersectionCloud9->resizeTheRGBTable();
							intersectionCloud9->setPointColor(intersectionCloud9->size() - 1, ccColor::Rgb(127, 127, 127)); // gray
							Original_cloud_data = intersectionCloud9;
							Reference_Original_cloud_data = intersectionCloud9;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(127, 127, 127)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							LT_Lighting.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("LG_Traffic_lighting.csv", Assert_Count, false, false, false);

						});

					QObject::connect(LT_LightingUi.cancelButton, &QPushButton::clicked, &LT_Lighting, &QDialog::reject);

					QObject::connect(LT_LightingUi.CopyButton, &QPushButton::clicked, [=, &LT_Lighting]()
						{
							m_copiedValues_6.clear();

							m_copiedValues_6 << LT_LightingUi.lineEdit->text();
							m_copiedValues_6 << LT_LightingUi.comboBox_3->currentText();
							m_copiedValues_6 << LT_LightingUi.comboBox->currentText();
							m_copiedValues_6 << LT_LightingUi.comboBox_2->currentText();
							m_copiedValues_6 << LT_LightingUi.lineEdit_3->text();
							m_copiedValues_6 << LT_LightingUi.lineEdit_4->text();

							QString copiedText = m_copiedValues_6.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(LT_LightingUi.PasteButton, &QPushButton::clicked, [=, &LT_Lighting]()
						{
							QLineEdit* lineEdit = LT_LightingUi.lineEdit;
							QLineEdit* lineEdit3 = LT_LightingUi.lineEdit_3;
							QLineEdit* lineEdit4 = LT_LightingUi.lineEdit_4;
							QComboBox* comboBox3 = LT_LightingUi.comboBox_3;
							QComboBox* comboBox = LT_LightingUi.comboBox;
							QComboBox* comboBox2 = LT_LightingUi.comboBox_2;

							if (m_copiedValues_6.size() < 6) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_6[0]); // lineEdit_2
							comboBox3->setCurrentText(m_copiedValues_6[1]);
							comboBox->setCurrentText(m_copiedValues_6[2]); // comboBox
							comboBox2->setCurrentText(m_copiedValues_6[3]); // comboBox_2
							lineEdit3->setText(m_copiedValues_6[4]); // lineEdit_3
							lineEdit4->setText(m_copiedValues_6[5]);

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_6.join(","));

						});

					LT_Lighting.exec();
					}
				else if (bLinks)
				{
					ccLog::Print("Entered into bLinks");
					original = false;
					m_active_bool = "bLinks";

					QDialog LK_Links;
					Ui::LK_Links LK_LinksUi{};
					LK_LinksUi.setupUi(&LK_Links);

					LK_LinksUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					LK_LinksUi.lineEdit_4->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
						{"LK_Margin",LK_LinksUi.comboBox}

					};
					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{

								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}
					QObject::connect(LK_LinksUi.okbutton, &QPushButton::clicked, [=, &LK_Links]()
						{
							QStringList dataToWrite = {
								sanitizeText(LK_LinksUi.lineEdit_2->text()),
								sanitizeText(LK_LinksUi.lineEdit->text()),
								LK_LinksUi.comboBox->currentText(),
								sanitizeText(LK_LinksUi.lineEdit_3->text()),
								sanitizeText(LK_LinksUi.lineEdit_4->text())

							};

							if (dataToWrite.size() != 5)
							{
								ccLog::Error(QString("Invalid column count: Expected 5, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "LK_Links.csv";
							/*QString fileName = "LK_Links.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to LK_Links CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open LK_Links CSV file for writing.");
							}

							QString intersectionCloudName = "LK_Links";
							intersectionCloud10 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud10 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud10)
							{
								intersectionCloud10 = new ccPointCloud();
								intersectionCloud10->setName(intersectionCloudName);
								intersectionCloud10->setGlobalShift(scale);

								if (!intersectionCloud10->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for LK_Links cloud.");
									delete intersectionCloud10;
									return;
								}

								intersectionCloud10->resizeTheRGBTable();
								intersectionCloud10->showColors(true);
								intersectionCloud10->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud10);
								/*m_associatedWin->addToOwnDB(intersectionCloud10, false);*/
								Original_cloud_data = intersectionCloud10;
							}

							if (!intersectionCloud10->reserve(intersectionCloud10->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in LK_Links cloud.");
								return;
							}

							intersectionCloud10->addPoint(P);
							intersectionCloud10->resizeTheRGBTable();
							intersectionCloud10->setPointColor(intersectionCloud10->size() - 1, ccColor::Rgb(255, 187, 252)); // blue
							Original_cloud_data = intersectionCloud10;
							Reference_Original_cloud_data = intersectionCloud10;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(255, 187, 252)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							LK_Links.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("LK_Links.csv", Assert_Count, false, false, false);

						});

					QObject::connect(LK_LinksUi.cancelButton, &QPushButton::clicked, &LK_Links, &QDialog::reject);

					QObject::connect(LK_LinksUi.CopyButton, &QPushButton::clicked, [=, &LK_Links]()
						{
							m_copiedValues_7.clear();

							m_copiedValues_7 << LK_LinksUi.lineEdit->text();
							m_copiedValues_7 << LK_LinksUi.comboBox->currentText();
							m_copiedValues_7 << LK_LinksUi.lineEdit_3->text();

							QString copiedText = m_copiedValues_7.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(LK_LinksUi.PasteButton, &QPushButton::clicked, [=, &LK_Links]()
						{
							QLineEdit* lineEdit = LK_LinksUi.lineEdit;
							QLineEdit* lineEdit3 = LK_LinksUi.lineEdit_3;

							QComboBox* comboBox = LK_LinksUi.comboBox;


							if (m_copiedValues_7.size() < 3) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_7[0]); // lineEdit_2
							comboBox->setCurrentText(m_copiedValues_7[1]); // comboBox
							lineEdit3->setText(m_copiedValues_7[2]); // lineEdit_5

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_7.join(","));

						});

					LK_Links.exec();

					}
				else if (bOverpass)
				{
					ccLog::Print("Entered into bOverpass");
					original = false;
					m_active_bool = "bOverpass";

					QDialog OP_Overpass;
					Ui::OP_Overpass OP_OverpassUi{};
					OP_OverpassUi.setupUi(&OP_Overpass);

					OP_OverpassUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					OP_OverpassUi.lineEdit_5->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
						{"OP_Description",OP_OverpassUi.comboBox}
						/*{"OP_Obstacle",OP_OverpassUi.comboBox_2},*/

					};

					distance1 = 0.0;
					distance2 = 0.0;
					distance3 = 0.0;
					distance4 = 0.0;

					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{

								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}

					QObject::connect(OP_OverpassUi.height1, &QToolButton::clicked, [=, &OP_Overpass]() {

						if (Stored_polyline)
						{
							newtargetWin->removeFromOwnDB(Stored_polyline);
							delete Stored_polyline;
							Stored_polyline = nullptr;
						}

						QStringList dataToWrite = {
								sanitizeText(OP_OverpassUi.lineEdit_2->text()),
								sanitizeText(OP_OverpassUi.lineEdit->text()),
								OP_OverpassUi.comboBox->currentText(),
								sanitizeText(OP_OverpassUi.lineEdit_3->text()),
								/*OP_OverpassUi.comboBox_2->currentText(),*/
								sanitizeText(OP_OverpassUi.lineEdit_4->text()),
								sanitizeText(OP_OverpassUi.lineEdit_5->text())

						};

						lastColumnValue = dataToWrite.last();

						if (dataToWrite.size() != 6)
						{
							ccLog::Error(QString("Invalid column count: Expected 6, but got %1. Data not written.").arg(dataToWrite.size()));
							return; // Do not proceed with writing
						}

						QString fileName = selected_Path + "/" + "OP_Overpass.csv";
						/*QString fileName = "OP_Overpass.csv";*/
						QFile file(fileName);
						if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
						{
							QTextStream stream(&file);
							stream << dataToWrite.join(";") << "\n";
							file.close();
							ccLog::Print("Data saved to OP_Overpass CSV file.");
						}
						else
						{
							ccLog::Error("Failed to open OP_Overpass CSV file for writing.");
						}

						auto roundToTwoDecimals = [](double number, int decimalPlaces) -> double {
							double multiplier = std::pow(10, decimalPlaces);  // 10^decimalPlaces
							return std::round(number * multiplier) / multiplier;
							};

						QStringList coordinates = lastColumnValue.split(',');
						if (coordinates.size() == 3) // Ensure the value has exactly three components
						{
							double xRounded = roundToTwoDecimals(coordinates[0].trimmed().toDouble(), 3);
							double yRounded = roundToTwoDecimals(coordinates[1].trimmed().toDouble(), 3);
							double zRounded = roundToTwoDecimals(coordinates[2].trimmed().toDouble(), 3);

							LastX = QString::number(xRounded, 'f', 2);
							LastY = QString::number(yRounded, 'f', 2);
							LastZ = QString::number(zRounded, 'f', 2);

							ccLog::Print(QString("Extracted Coordinates: LastX = %1, LastY = %2, LastZ = %3")
								.arg(LastX)
								.arg(LastY)
								.arg(LastZ));
						}
						else
						{
							ccLog::Error("Last column value does not contain valid X, Y, Z coordinates.");
						}

						QString intersectionCloudName = "OP_Overpass";
						intersectionCloud11 = nullptr;

						for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
						{
							ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
							if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
							{
								intersectionCloud7 = static_cast<ccPointCloud*>(child);
								break;
							}
						}

						if (!intersectionCloud11)
						{
							intersectionCloud11 = new ccPointCloud();
							intersectionCloud11->setName(intersectionCloudName);
							intersectionCloud11->setGlobalShift(scale);

							if (!intersectionCloud11->reserve(1000))
							{
								ccLog::Error("Failed to reserve memory for VS_Vertical_signs cloud.");
								delete intersectionCloud11;
								return;
							}

							intersectionCloud11->resizeTheRGBTable();
							intersectionCloud11->showColors(true);
							intersectionCloud11->setPointSize(16);

							MainWindow::TheInstance()->addToDB(intersectionCloud11);
							/*m_associatedWin->addToOwnDB(intersectionCloud11, false);*/
							Original_cloud_data = intersectionCloud11;
						}

						if (!intersectionCloud11->reserve(intersectionCloud11->size() + 1))
						{
							ccLog::Error("Failed to reserve space for new point in VS_Vertical_signs cloud.");
							return;
						}

						intersectionCloud11->addPoint(P);
						intersectionCloud11->resizeTheRGBTable();
						intersectionCloud11->setPointColor(intersectionCloud11->size() - 1, ccColor::Rgb(255, 0, 127)); // blue
						Original_cloud_data = intersectionCloud11;
						Reference_Original_cloud_data = intersectionCloud11;

						// Add to "Temp_Cloud" cloud in newtargetWin (if ID is 3)
						if (newtargetWin && newtargetWin->getUniqueID() == 3)
						{
							QString tempCloudName = "Temp_Cloud";
							ccPointCloud* tempCloud = nullptr;

							for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
								{
									tempCloud = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!tempCloud)
							{
								tempCloud = new ccPointCloud();
								tempCloud->setName(tempCloudName);
								tempCloud->setGlobalShift(scale);

								if (!tempCloud->reserve(100))
								{
									ccLog::Error("Failed to reserve memory for Temp_Cloud.");
									delete tempCloud;
									return;
								}

								tempCloud->resizeTheRGBTable();
								tempCloud->showColors(true);
								tempCloud->setPointSize(16);

								MainWindow::TheInstance()->addToDB(tempCloud);
								/*newtargetWin->addToOwnDB(tempCloud, false);*/
								Temporary_cloud_data = tempCloud;
							}

							if (!tempCloud->reserve(tempCloud->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
								return;
							}

							tempCloud->addPoint(P);
							tempCloud->resizeTheRGBTable();
							tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(255, 0, 127)); // blue

							newtargetWin->redraw();
							newtargetWin->refresh();

							// Add label to m_Win2
							if (m_Win2)
							{
								label = new cc2DLabel();
								label->addPickedPoint(cloud, pi.itemIndex);
								label->setVisible(true);
								label->setDisplayedIn2D(false);
								label->displayPointLegend(false);
								label->setCollapsed(true);
								m_Win2->addToOwnDB(label);
								m_Win2->redraw();
							}
						}

						if (m_associatedWin)
						{
							m_associatedWin->redraw();
						}

						OP_Overpass.accept();
						Original_Data_Cloud1 = true;
						countRowsInCSV("OP_Overpass.csv", Assert_Count, false, false, false);

						addNew = true;
						dis1 = true;
						dis2 = false;
						dis3 = false;
						dis4 = false;
						bOverpass = false;

						});

					QObject::connect(OP_OverpassUi.okbutton, &QPushButton::clicked, [=, &OP_Overpass]()
						{
							QStringList dataToWrite = {
								sanitizeText(OP_OverpassUi.lineEdit_2->text()),
								sanitizeText(OP_OverpassUi.lineEdit->text()),
								OP_OverpassUi.comboBox->currentText(),
								sanitizeText(OP_OverpassUi.lineEdit_3->text()),
								/*OP_OverpassUi.comboBox_2->currentText(),*/
								sanitizeText(OP_OverpassUi.lineEdit_4->text()),
								sanitizeText(OP_OverpassUi.lineEdit_5->text())

							};

							if (dataToWrite.size() != 6)
							{
								ccLog::Error(QString("Invalid column count: Expected 7, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "OP_Overpass.csv";
							/*QString fileName = "OP_Overpass.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to OP_Overpass CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open OP_Overpass CSV file for writing.");
							}

							QString intersectionCloudName = "OP_Overpass";
							intersectionCloud11 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud11 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud11)
							{
								intersectionCloud11 = new ccPointCloud();
								intersectionCloud11->setName(intersectionCloudName);
								intersectionCloud11->setGlobalShift(scale);

								if (!intersectionCloud11->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for OP_Overpass cloud.");
									delete intersectionCloud11;
									return;
								}

								intersectionCloud11->resizeTheRGBTable();
								intersectionCloud11->showColors(true);
								intersectionCloud11->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud11);
								/*m_associatedWin->addToOwnDB(intersectionCloud11, false);*/
								Original_cloud_data = intersectionCloud11;
							}

							if (!intersectionCloud11->reserve(intersectionCloud11->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in OP_Overpass cloud.");
								return;
							}

							intersectionCloud11->addPoint(P);
							intersectionCloud11->resizeTheRGBTable();
							intersectionCloud11->setPointColor(intersectionCloud11->size() - 1, ccColor::Rgb(255, 0, 127)); // blue
							Original_cloud_data = intersectionCloud11;
							Reference_Original_cloud_data = intersectionCloud11;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(255, 0, 127)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							OP_Overpass.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("OP_Overpass.csv", Assert_Count, false, false, false);

						});

					QObject::connect(OP_OverpassUi.cancelButton, &QPushButton::clicked, &OP_Overpass, &QDialog::reject);


					QObject::connect(OP_OverpassUi.CopyButton, &QPushButton::clicked, [=, &OP_Overpass]()
						{
							m_copiedValues_8.clear();

							m_copiedValues_8 << OP_OverpassUi.lineEdit->text();
							m_copiedValues_8 << OP_OverpassUi.comboBox->currentText();
							m_copiedValues_8 << OP_OverpassUi.lineEdit_3->text();
							/*m_copiedValues_8 << OP_OverpassUi.comboBox_2->currentText();*/
							m_copiedValues_8 << OP_OverpassUi.lineEdit_4->text();

							QString copiedText = m_copiedValues_8.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(OP_OverpassUi.PasteButton, &QPushButton::clicked, [=, &OP_Overpass]()
						{
							QLineEdit* lineEdit = OP_OverpassUi.lineEdit;
							QLineEdit* lineEdit3 = OP_OverpassUi.lineEdit_3;
							QLineEdit* lineEdit4 = OP_OverpassUi.lineEdit_4;
							QComboBox* comboBox = OP_OverpassUi.comboBox;
							/*QComboBox* comboBox2 = OP_OverpassUi.comboBox_2;*/

							if (m_copiedValues_8.size() < 5) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_8[0]); // lineEdit_2
							comboBox->setCurrentText(m_copiedValues_8[1]); // comboBox
							lineEdit3->setText(m_copiedValues_8[2]); // lineEdit_3
							//comboBox2->setCurrentText(m_copiedValues_8[3]); // comboBox_2
							lineEdit4->setText(m_copiedValues_8[4]);

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_8.join(","));

						});

					OP_Overpass.exec();
					}
				else if (bRailway_crossing)
				{
					ccLog::Print("Entered into bRailway_crossing");
					original = false;
					m_active_bool = "bRailway_crossing";

					QDialog RC_Railway_crossing;
					Ui::RC_Railway_crossing RC_Railway_crossingUi{};
					RC_Railway_crossingUi.setupUi(&RC_Railway_crossing);

					RC_Railway_crossingUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					RC_Railway_crossingUi.lineEdit_5->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QObject::connect(RC_Railway_crossingUi.okbutton, &QPushButton::clicked, [=, &RC_Railway_crossing]()
						{
							QStringList dataToWrite = {
								sanitizeText(RC_Railway_crossingUi.lineEdit_2->text()),
								sanitizeText(RC_Railway_crossingUi.lineEdit->text()),
								sanitizeText(RC_Railway_crossingUi.lineEdit_4->text()),
								sanitizeText(RC_Railway_crossingUi.lineEdit_5->text()),

							};

							if (dataToWrite.size() != 4)
							{
								ccLog::Error(QString("Invalid column count: Expected 4, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "RC_Railway_crossing.csv";
							/*QString fileName = "RC_Railway_crossing.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to RC_Railway_crossing CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open RC_Railway_crossing CSV file for writing.");
							}

							QString intersectionCloudName = "RC_Railway_crossing";
							intersectionCloud12 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud12 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud12)
							{
								intersectionCloud12 = new ccPointCloud();
								intersectionCloud12->setName(intersectionCloudName);
								intersectionCloud12->setGlobalShift(scale);

								if (!intersectionCloud12->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for RC_Railway_crossing cloud.");
									delete intersectionCloud12;
									return;
								}

								intersectionCloud12->resizeTheRGBTable();
								intersectionCloud12->showColors(true);
								intersectionCloud12->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud12);
								/*m_associatedWin->addToOwnDB(intersectionCloud12, false);*/
								Original_cloud_data = intersectionCloud12;
							}

							if (!intersectionCloud12->reserve(intersectionCloud12->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in RC_Railway_crossing cloud.");
								return;
							}

							intersectionCloud12->addPoint(P);
							intersectionCloud12->resizeTheRGBTable();
							intersectionCloud12->setPointColor(intersectionCloud12->size() - 1, ccColor::Rgb(153, 153, 0));
							Original_cloud_data = intersectionCloud12;
							Reference_Original_cloud_data = intersectionCloud12;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(153, 153, 0)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							RC_Railway_crossing.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("RC_Railway_crossing.csv", Assert_Count, false, false, false);

						});

					QObject::connect(RC_Railway_crossingUi.cancelButton, &QPushButton::clicked, &RC_Railway_crossing, &QDialog::reject);

					QObject::connect(RC_Railway_crossingUi.CopyButton, &QPushButton::clicked, [=, &RC_Railway_crossing]()
						{
							m_copiedValues_9.clear();

							m_copiedValues_9 << RC_Railway_crossingUi.lineEdit->text();
							m_copiedValues_9 << RC_Railway_crossingUi.lineEdit_4->text();

							QString copiedText = m_copiedValues_9.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(RC_Railway_crossingUi.PasteButton, &QPushButton::clicked, [=, &RC_Railway_crossing]()
						{
							QLineEdit* lineEdit = RC_Railway_crossingUi.lineEdit;
							QLineEdit* lineEdit4 = RC_Railway_crossingUi.lineEdit_4;

							if (m_copiedValues_9.size() < 2) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_9[0]); // lineEdit_2
							lineEdit4->setText(m_copiedValues_9[1]); // lineEdit_3


							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_9.join(","));

						});

					RC_Railway_crossing.exec();

					}
				else if (bRoundabout)
				{
					ccLog::Print("Entered into bRoundabout");
					original = false;
					m_active_bool = "bRoundabout";

					QDialog RD_Roundabout;
					Ui::RD_Roundabout RD_RoundaboutUi{};
					RD_RoundaboutUi.setupUi(&RD_Roundabout);

					RD_RoundaboutUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					RD_RoundaboutUi.lineEdit_4->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
						{"RD_Description",RD_RoundaboutUi.comboBox},
					};

					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{

								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}

					QObject::connect(RD_RoundaboutUi.okbutton, &QPushButton::clicked, [=, &RD_Roundabout]()
						{
							QStringList dataToWrite = {
								sanitizeText(RD_RoundaboutUi.lineEdit_2->text()),
								sanitizeText(RD_RoundaboutUi.lineEdit->text()),
								RD_RoundaboutUi.comboBox->currentText(),
								sanitizeText(RD_RoundaboutUi.lineEdit_3->text()),
								sanitizeText(RD_RoundaboutUi.lineEdit_4->text()),

							};

							if (dataToWrite.size() != 5)
							{
								ccLog::Error(QString("Invalid column count: Expected 5, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "RD_Roundabout.csv";
							/*QString fileName = "RD_Roundabout.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to RD_Roundabout CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open RD_Roundabout CSV file for writing.");
							}

							QString intersectionCloudName = "RD_Roundabout";
							intersectionCloud13 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud13 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud13)
							{
								intersectionCloud13 = new ccPointCloud();
								intersectionCloud13->setName(intersectionCloudName);
								intersectionCloud13->setGlobalShift(scale);

								if (!intersectionCloud13->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for RD_Roundabout cloud.");
									delete intersectionCloud13;
									return;
								}

								intersectionCloud13->resizeTheRGBTable();
								intersectionCloud13->showColors(true);
								intersectionCloud13->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud13);
								/*m_associatedWin->addToOwnDB(intersectionCloud13, false);*/
								Original_cloud_data = intersectionCloud13;
							}

							if (!intersectionCloud13->reserve(intersectionCloud13->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in RD_Roundabout cloud.");
								return;
							}

							intersectionCloud13->addPoint(P);
							intersectionCloud13->resizeTheRGBTable();
							intersectionCloud13->setPointColor(intersectionCloud13->size() - 1, ccColor::Rgb(170, 0, 255));
							Original_cloud_data = intersectionCloud13;
							Reference_Original_cloud_data = intersectionCloud13;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(170, 0, 255)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							RD_Roundabout.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("RD_Roundabout.csv", Assert_Count, false, false, false);

						});

					QObject::connect(RD_RoundaboutUi.cancelButton, &QPushButton::clicked, &RD_Roundabout, &QDialog::reject);

					QObject::connect(RD_RoundaboutUi.CopyButton, &QPushButton::clicked, [=, &RD_Roundabout]()
						{
							m_copiedValues_10.clear();

							m_copiedValues_10 << RD_RoundaboutUi.lineEdit->text();
							m_copiedValues_10 << RD_RoundaboutUi.comboBox->currentText();
							m_copiedValues_10 << RD_RoundaboutUi.lineEdit_3->text();


							QString copiedText = m_copiedValues_10.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(RD_RoundaboutUi.PasteButton, &QPushButton::clicked, [=, &RD_Roundabout]()
						{
							QLineEdit* lineEdit = RD_RoundaboutUi.lineEdit;
							QLineEdit* lineEdit3 = RD_RoundaboutUi.lineEdit_3;
							QComboBox* comboBox = RD_RoundaboutUi.comboBox;


							if (m_copiedValues_10.size() < 3) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_10[0]); // lineEdit_2
							comboBox->setCurrentText(m_copiedValues_10[1]); // comboBox
							lineEdit3->setText(m_copiedValues_10[2]); // lineEdit_3

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_10.join(","));

						});

					RD_Roundabout.exec();
					}
				else if (bRoad_marking_point)
				{
					ccLog::Print("Entered into bRoad_marking_point");
					original = false;
					m_active_bool = "bRoad_marking_point";

					QDialog RP_Road_marking_point;
					Ui::RP_Road_marking_point RP_Road_marking_pointUi{};
					RP_Road_marking_pointUi.setupUi(&RP_Road_marking_point);

					RP_Road_marking_pointUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					RP_Road_marking_pointUi.lineEdit_5->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
						{"RP_Margin",RP_Road_marking_pointUi.comboBox},
					};
					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{

								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}
					QObject::connect(RP_Road_marking_pointUi.okbutton, &QPushButton::clicked, [=, &RP_Road_marking_point]()
						{
							QStringList dataToWrite = {
								sanitizeText(RP_Road_marking_pointUi.lineEdit_2->text()),
								sanitizeText(RP_Road_marking_pointUi.lineEdit->text()),
								sanitizeText(RP_Road_marking_pointUi.lineEdit_3->text()),
								RP_Road_marking_pointUi.comboBox->currentText(),
								sanitizeText(RP_Road_marking_pointUi.lineEdit_4->text()),
								sanitizeText(RP_Road_marking_pointUi.lineEdit_5->text()),

							};

							if (dataToWrite.size() != 6)
							{
								ccLog::Error(QString("Invalid column count: Expected 6, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "RP_Road_marking_point.csv";
							/*QString fileName = "RP_Road_marking_point.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to RP_Road_marking_point CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open RP_Road_marking_point CSV file for writing.");
							}

							QString intersectionCloudName = "RP_Road_marking_point";
							intersectionCloud14 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud14 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud14)
							{
								intersectionCloud14 = new ccPointCloud();
								intersectionCloud14->setName(intersectionCloudName);
								intersectionCloud14->setGlobalShift(scale);

								if (!intersectionCloud14->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for RP_Road_marking_point cloud.");
									delete intersectionCloud14;
									return;
								}

								intersectionCloud14->resizeTheRGBTable();
								intersectionCloud14->showColors(true);
								intersectionCloud14->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud14);
								/*m_associatedWin->addToOwnDB(intersectionCloud14, false);*/
								Original_cloud_data = intersectionCloud14;
							}

							if (!intersectionCloud14->reserve(intersectionCloud14->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in RP_Road_marking_point cloud.");
								return;
							}

							intersectionCloud14->addPoint(P);
							intersectionCloud14->resizeTheRGBTable();
							intersectionCloud14->setPointColor(intersectionCloud14->size() - 1, ccColor::Rgb(255, 85, 127));
							Original_cloud_data = intersectionCloud14;
							Reference_Original_cloud_data = intersectionCloud14;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(255, 85, 127)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							RP_Road_marking_point.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("RP_Road_marking_point.csv", Assert_Count, false, false, false);

						});

					QObject::connect(RP_Road_marking_pointUi.cancelButton, &QPushButton::clicked, &RP_Road_marking_point, &QDialog::reject);

					QObject::connect(RP_Road_marking_pointUi.CopyButton, &QPushButton::clicked, [=, &RP_Road_marking_point]()
						{
							m_copiedValues_11.clear();

							m_copiedValues_11 << RP_Road_marking_pointUi.lineEdit->text();
							m_copiedValues_11 << RP_Road_marking_pointUi.lineEdit_3->text();
							m_copiedValues_11 << RP_Road_marking_pointUi.comboBox->currentText();
							m_copiedValues_11 << RP_Road_marking_pointUi.lineEdit_4->text();

							QString copiedText = m_copiedValues_11.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(RP_Road_marking_pointUi.PasteButton, &QPushButton::clicked, [=, &RP_Road_marking_point]()
						{
							QLineEdit* lineEdit = RP_Road_marking_pointUi.lineEdit;
							QLineEdit* lineEdit3 = RP_Road_marking_pointUi.lineEdit_3;
							QLineEdit* lineEdit4 = RP_Road_marking_pointUi.lineEdit_4;
							QComboBox* comboBox = RP_Road_marking_pointUi.comboBox;


							if (m_copiedValues_11.size() < 4) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_11[0]); // lineEdit_2
							lineEdit3->setText(m_copiedValues_11[1]); // comboBox_2
							comboBox->setCurrentText(m_copiedValues_11[2]); // comboBox
							lineEdit4->setText(m_copiedValues_11[3]); // lineEdit_3

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_11.join(","));

						});

					RP_Road_marking_point.exec();

					}
				else if (bSign_support)
				{
					ccLog::Print("Entered into bSign_support");
					original = false;
					m_active_bool = "bSign_support";

					distance1 = 0.0;
					distance2 = 0.0;
					distance3 = 0.0;
					distance4 = 0.0;

					QDialog SS_Sign_support;
					Ui::SS_Sign_support SS_Sign_supportUi{};
					SS_Sign_supportUi.setupUi(&SS_Sign_support);

					SS_Sign_supportUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					SS_Sign_supportUi.lineEdit_5->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
						{"SS_Margin",SS_Sign_supportUi.comboBox},
						{"SS_Post_Type",SS_Sign_supportUi.comboBox_2},

					};

					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{

								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}

					QObject::connect(SS_Sign_supportUi.height1, &QToolButton::clicked, [=, &SS_Sign_support]()
						{
							if (Stored_polyline)
							{
								newtargetWin->removeFromOwnDB(Stored_polyline);
								delete Stored_polyline;
								Stored_polyline = nullptr;
							}

							QStringList dataToWrite = {
							sanitizeText(SS_Sign_supportUi.lineEdit_2->text()),
							sanitizeText(SS_Sign_supportUi.lineEdit->text()),
							SS_Sign_supportUi.comboBox->currentText(),
							SS_Sign_supportUi.comboBox_2->currentText(),
							sanitizeText(SS_Sign_supportUi.lineEdit_3->text()),
							sanitizeText(SS_Sign_supportUi.lineEdit_4->text()),
							sanitizeText(SS_Sign_supportUi.lineEdit_5->text()),
							};

							lastColumnValue = dataToWrite.last();

							if (dataToWrite.size() != 7)
							{
								ccLog::Error(QString("Invalid column count: Expected 11, but got %1. Data not written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "SS_Sign_support.csv";
							QFile file(fileName);


							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to VS_Vertical_Signs CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open VS_Vertical_Signs CSV file for writing.");
							}

							auto roundToTwoDecimals = [](double number, int decimalPlaces) -> double {
								double multiplier = std::pow(10, decimalPlaces);  // 10^decimalPlaces
								return std::round(number * multiplier) / multiplier;
								};

							QStringList coordinates = lastColumnValue.split(',');
							if (coordinates.size() == 3) // Ensure the value has exactly three components
							{
								double xRounded = roundToTwoDecimals(coordinates[0].trimmed().toDouble(), 3);
								double yRounded = roundToTwoDecimals(coordinates[1].trimmed().toDouble(), 3);
								double zRounded = roundToTwoDecimals(coordinates[2].trimmed().toDouble(), 3);

								LastX = QString::number(xRounded, 'f', 2);
								LastY = QString::number(yRounded, 'f', 2);
								LastZ = QString::number(zRounded, 'f', 2);

								ccLog::Print(QString("Extracted Coordinates: LastX = %1, LastY = %2, LastZ = %3")
									.arg(LastX)
									.arg(LastY)
									.arg(LastZ));
							}
							else
							{
								ccLog::Error("Last column value does not contain valid X, Y, Z coordinates.");
							}


							QString intersectionCloudName = "SS_Sign_support";
							intersectionCloud15 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud15 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud15)
							{
								intersectionCloud15 = new ccPointCloud();
								intersectionCloud15->setName(intersectionCloudName);
								intersectionCloud15->setGlobalShift(scale);

								if (!intersectionCloud15->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for VS_Vertical_signs cloud.");
									delete intersectionCloud15;
									return;
								}

								intersectionCloud15->resizeTheRGBTable();
								intersectionCloud15->showColors(true);
								intersectionCloud15->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud15);
								m_associatedWin->addToOwnDB(intersectionCloud15, false);
								Original_cloud_data = intersectionCloud15;
							}

							if (!intersectionCloud15->reserve(intersectionCloud15->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in VS_Vertical_signs cloud.");
								return;
							}

							intersectionCloud15->addPoint(P);
							intersectionCloud15->resizeTheRGBTable();
							intersectionCloud15->setPointColor(intersectionCloud15->size() - 1, ccColor::Rgb(173, 115, 173)); // blue
							Original_cloud_data = intersectionCloud15;
							Reference_Original_cloud_data = intersectionCloud15;

							// Add to "Temp_Cloud" cloud in newtargetWin (if ID is 3)
							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									newtargetWin->addToOwnDB(tempCloud, false);
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(173, 115, 173)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}
							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							SS_Sign_support.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("SS_Sign_support.csv", Assert_Count, false, false, false);

							addNew = true;
							dis1 = true;
							dis2 = false;
							dis3 = false;
							dis4 = false;
							bSign_support = false;

						});

					QObject::connect(SS_Sign_supportUi.okbutton, &QPushButton::clicked, [=, &SS_Sign_support]()
						{
							QStringList dataToWrite = {
								sanitizeText(SS_Sign_supportUi.lineEdit_2->text()),
								sanitizeText(SS_Sign_supportUi.lineEdit->text()),
								SS_Sign_supportUi.comboBox->currentText(),
								SS_Sign_supportUi.comboBox_2->currentText(),
								sanitizeText(SS_Sign_supportUi.lineEdit_3->text()),
								sanitizeText(SS_Sign_supportUi.lineEdit_4->text()),
								sanitizeText(SS_Sign_supportUi.lineEdit_5->text()),
							};

							if (dataToWrite.size() != 7)
							{
								ccLog::Error(QString("Invalid column count: Expected 6, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "SS_Sign_support.csv";
							/*QString fileName = "SS_Sign_support.csv";*/
							QFile file(fileName);


							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to SS_Sign_support CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open SS_Sign_support CSV file for writing.");
							}

							QString intersectionCloudName = "SS_Sign_support";
							intersectionCloud15 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud15 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud15)
							{
								intersectionCloud15 = new ccPointCloud();
								intersectionCloud15->setName(intersectionCloudName);
								intersectionCloud15->setGlobalShift(scale);

								if (!intersectionCloud15->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for SS_Sign_support cloud.");
									delete intersectionCloud15;
									return;
								}

								intersectionCloud15->resizeTheRGBTable();
								intersectionCloud15->showColors(true);
								intersectionCloud15->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud15);
								/*m_associatedWin->addToOwnDB(intersectionCloud15, false);*/
								Original_cloud_data = intersectionCloud15;
							}

							if (!intersectionCloud15->reserve(intersectionCloud15->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in SS_Sign_support cloud.");
								return;
							}

							intersectionCloud15->addPoint(P);
							intersectionCloud15->resizeTheRGBTable();
							intersectionCloud15->setPointColor(intersectionCloud15->size() - 1, ccColor::Rgb(173, 115, 173)); // blue
							Original_cloud_data = intersectionCloud15;
							Reference_Original_cloud_data = intersectionCloud15;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(173, 115, 173)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							SS_Sign_support.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("SS_Sign_support.csv", Assert_Count, false, false, false);

						});

					QObject::connect(SS_Sign_supportUi.cancelButton, &QPushButton::clicked, &SS_Sign_support, &QDialog::reject);

					QObject::connect(SS_Sign_supportUi.CopyButton, &QPushButton::clicked, [=, &SS_Sign_support]()
						{
							m_copiedValues_12.clear();

							m_copiedValues_12 << SS_Sign_supportUi.lineEdit->text();
							m_copiedValues_12 << SS_Sign_supportUi.comboBox->currentText();
							m_copiedValues_12 << SS_Sign_supportUi.comboBox_2->currentText();
							m_copiedValues_12 << SS_Sign_supportUi.lineEdit_3->text();
							m_copiedValues_12 << SS_Sign_supportUi.lineEdit_4->text();


							QString copiedText = m_copiedValues_12.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(SS_Sign_supportUi.PasteButton, &QPushButton::clicked, [=, &SS_Sign_support]()
						{
							QLineEdit* lineEdit = SS_Sign_supportUi.lineEdit;
							QLineEdit* lineEdit3 = SS_Sign_supportUi.lineEdit_3;
							QLineEdit* lineEdit4 = SS_Sign_supportUi.lineEdit_4;
							QComboBox* comboBox = SS_Sign_supportUi.comboBox;
							QComboBox* comboBox2 = SS_Sign_supportUi.comboBox_2;

							if (m_copiedValues_12.size() < 5) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_12[0]); // lineEdit_2
							comboBox->setCurrentText(m_copiedValues_12[1]); // comboBox
							comboBox2->setCurrentText(m_copiedValues_12[2]); // comboBox_2
							lineEdit3->setText(m_copiedValues_12[3]); // lineEdit_3
							lineEdit4->setText(m_copiedValues_12[4]);
							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_12.join(","));

						});

					SS_Sign_support.exec();
					}
				else if (bTraffic_calming_elements)
				{
					ccLog::Print("Entered into bTraffic_calming_elements");
					original = false;
					m_active_bool = "bTraffic_calming_elements";

					QDialog TC_Traffic_calming_elements;
					Ui::TC_Traffic_calming_elements TC_Traffic_calming_elementsUi{};
					TC_Traffic_calming_elementsUi.setupUi(&TC_Traffic_calming_elements);

					TC_Traffic_calming_elementsUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					TC_Traffic_calming_elementsUi.lineEdit_4->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
						{"TC_Description",TC_Traffic_calming_elementsUi.comboBox},
					};

					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{

								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}

					QObject::connect(TC_Traffic_calming_elementsUi.okbutton, &QPushButton::clicked, [=, &TC_Traffic_calming_elements]()
						{
							QStringList dataToWrite = {
								sanitizeText(TC_Traffic_calming_elementsUi.lineEdit_2->text()),
								sanitizeText(TC_Traffic_calming_elementsUi.lineEdit->text()),
								TC_Traffic_calming_elementsUi.comboBox->currentText(),
								sanitizeText(TC_Traffic_calming_elementsUi.lineEdit_3->text()),
								sanitizeText(TC_Traffic_calming_elementsUi.lineEdit_4->text()),

							};

							if (dataToWrite.size() != 5)
							{
								ccLog::Error(QString("Invalid column count: Expected 5, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "TC_Traffic_calming_elements.csv";
							/*QString fileName = "TC_Traffic_calming_elements.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to TC_Traffic_calming_elements CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open TC_Traffic_calming_elements CSV file for writing.");
							}

							QString intersectionCloudName = "TC_Traffic_calming_elements";
							intersectionCloud16 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud16 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud16)
							{
								intersectionCloud16 = new ccPointCloud();
								intersectionCloud16->setName(intersectionCloudName);
								intersectionCloud16->setGlobalShift(scale);

								if (!intersectionCloud16->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for TC_Traffic_calming_elements cloud.");
									delete intersectionCloud16;
									return;
								}

								intersectionCloud16->resizeTheRGBTable();
								intersectionCloud16->showColors(true);
								intersectionCloud16->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud16);
								/*m_associatedWin->addToOwnDB(intersectionCloud16, false);*/
								Original_cloud_data = intersectionCloud16;
							}

							if (!intersectionCloud16->reserve(intersectionCloud16->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in TC_Traffic_calming_elements cloud.");
								return;
							}

							intersectionCloud16->addPoint(P);
							intersectionCloud16->resizeTheRGBTable();
							intersectionCloud16->setPointColor(intersectionCloud16->size() - 1, ccColor::Rgb(170, 255, 0)); // blue
							Original_cloud_data = intersectionCloud16;
							Reference_Original_cloud_data = intersectionCloud16;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(170, 255, 0)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							TC_Traffic_calming_elements.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("TC_Traffic_calming_elements.csv", Assert_Count, false, false, false);

						});

					QObject::connect(TC_Traffic_calming_elementsUi.cancelButton, &QPushButton::clicked, &TC_Traffic_calming_elements, &QDialog::reject);

					QObject::connect(TC_Traffic_calming_elementsUi.CopyButton, &QPushButton::clicked, [=, &TC_Traffic_calming_elements]()
						{
							m_copiedValues_13.clear();

							m_copiedValues_13 << TC_Traffic_calming_elementsUi.lineEdit->text();
							m_copiedValues_13 << TC_Traffic_calming_elementsUi.comboBox->currentText();
							m_copiedValues_13 << TC_Traffic_calming_elementsUi.lineEdit_3->text();

							QString copiedText = m_copiedValues_13.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(TC_Traffic_calming_elementsUi.PasteButton, &QPushButton::clicked, [=, &TC_Traffic_calming_elements]()
						{
							QLineEdit* lineEdit = TC_Traffic_calming_elementsUi.lineEdit;
							QLineEdit* lineEdit3 = TC_Traffic_calming_elementsUi.lineEdit_3;

							QComboBox* comboBox = TC_Traffic_calming_elementsUi.comboBox;


							if (m_copiedValues_13.size() < 3) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_13[0]); // lineEdit_2
							comboBox->setCurrentText(m_copiedValues_13[1]); // comboBox
							lineEdit3->setText(m_copiedValues_13[2]); // lineEdit_3

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_13.join(","));

						});

					TC_Traffic_calming_elements.exec();


					}
				else if (bTraffic_lights)
				{
					ccLog::Print("Entered into bTraffic_lights");
					original = false;
					m_active_bool = "bTraffic_lights";

					QDialog TL_Traffic_lights;
					Ui::TL_Traffic_lights TL_Traffic_lightsUi{};
					TL_Traffic_lightsUi.setupUi(&TL_Traffic_lights);

					TL_Traffic_lightsUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					TL_Traffic_lightsUi.lineEdit_5->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
					{"TL_Description",TL_Traffic_lightsUi.comboBox},
					{"TL_Margin",TL_Traffic_lightsUi.comboBox_2},
					};

					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{
								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}

					QObject::connect(TL_Traffic_lightsUi.okbutton, &QPushButton::clicked, [=, &TL_Traffic_lights]()
						{
							QStringList dataToWrite = {
								sanitizeText(TL_Traffic_lightsUi.lineEdit_2->text()),
								sanitizeText(TL_Traffic_lightsUi.lineEdit->text()),
								TL_Traffic_lightsUi.comboBox->currentText(),
								TL_Traffic_lightsUi.comboBox_2->currentText(),
								sanitizeText(TL_Traffic_lightsUi.lineEdit_3->text()),
								sanitizeText(TL_Traffic_lightsUi.lineEdit_4->text()),
								sanitizeText(TL_Traffic_lightsUi.lineEdit_5->text())
							};

							if (dataToWrite.size() != 7)
							{
								ccLog::Error(QString("Invalid column count: Expected 7, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "TL_Traffic_lights.csv";
							/*QString fileName = "TL_Traffic_lights.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to TL_Traffic_lights CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open TL_Traffic_lights CSV file for writing.");
							}

							QString intersectionCloudName = "TL_Traffic_lights";
							intersectionCloud17 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud17 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud17)
							{
								intersectionCloud17 = new ccPointCloud();
								intersectionCloud17->setName(intersectionCloudName);
								intersectionCloud17->setGlobalShift(scale);

								if (!intersectionCloud17->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for TL_Traffic_lights cloud.");
									delete intersectionCloud17;
									return;
								}

								intersectionCloud17->resizeTheRGBTable();
								intersectionCloud17->showColors(true);
								intersectionCloud17->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud17);
								/*m_associatedWin->addToOwnDB(intersectionCloud17, false);*/
								Original_cloud_data = intersectionCloud17;
							}

							if (!intersectionCloud17->reserve(intersectionCloud17->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in TL_Traffic_lights cloud.");
								return;
							}

							intersectionCloud17->addPoint(P);
							intersectionCloud17->resizeTheRGBTable();
							intersectionCloud17->setPointColor(intersectionCloud17->size() - 1, ccColor::Rgb(255, 190, 127)); // blue
							Original_cloud_data = intersectionCloud17;
							Reference_Original_cloud_data = intersectionCloud17;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(255, 190, 127)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							TL_Traffic_lights.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("TL_Traffic_lights.csv", Assert_Count, false, false, false);

						});

					QObject::connect(TL_Traffic_lightsUi.cancelButton, &QPushButton::clicked, &TL_Traffic_lights, &QDialog::reject);


					QObject::connect(TL_Traffic_lightsUi.CopyButton, &QPushButton::clicked, [=, &TL_Traffic_lights]()
						{
							m_copiedValues_14.clear();

							m_copiedValues_14 << TL_Traffic_lightsUi.lineEdit->text();
							m_copiedValues_14 << TL_Traffic_lightsUi.comboBox->currentText();
							m_copiedValues_14 << TL_Traffic_lightsUi.comboBox_2->currentText();
							m_copiedValues_14 << TL_Traffic_lightsUi.lineEdit_3->text();
							m_copiedValues_14 << TL_Traffic_lightsUi.lineEdit_4->text();

							QString copiedText = m_copiedValues_14.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(TL_Traffic_lightsUi.PasteButton, &QPushButton::clicked, [=, &TL_Traffic_lights]()
						{
							QLineEdit* lineEdit = TL_Traffic_lightsUi.lineEdit;
							QLineEdit* lineEdit3 = TL_Traffic_lightsUi.lineEdit_3;
							QLineEdit* lineEdit4 = TL_Traffic_lightsUi.lineEdit_4;
							QComboBox* comboBox = TL_Traffic_lightsUi.comboBox;
							QComboBox* comboBox2 = TL_Traffic_lightsUi.comboBox_2;

							if (m_copiedValues_14.size() < 5) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_14[0]); // lineEdit_2
							comboBox->setCurrentText(m_copiedValues_14[1]); // comboBox
							comboBox2->setCurrentText(m_copiedValues_14[2]); // comboBox_2
							lineEdit3->setText(m_copiedValues_14[3]); // lineEdit_3
							lineEdit4->setText(m_copiedValues_14[4]); // lineEdit_4

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_14.join(","));

						});

					TL_Traffic_lights.exec();
					}
				else if (bVariable_message_panel)
				{
					ccLog::Print("Entered into bVariable_message_panel");
					original = false;
					m_active_bool = "bVariable_message_panel";

					QDialog VM_Variable_message_panel;
					Ui::VM_Variable_message_panel VM_Variable_message_panelUi{};
					VM_Variable_message_panelUi.setupUi(&VM_Variable_message_panel);

					VM_Variable_message_panelUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					VM_Variable_message_panelUi.lineEdit_4->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QObject::connect(VM_Variable_message_panelUi.okbutton, &QPushButton::clicked, [=, &VM_Variable_message_panel]()
						{
							QStringList dataToWrite = {
								sanitizeText(VM_Variable_message_panelUi.lineEdit_2->text()),
								sanitizeText(VM_Variable_message_panelUi.lineEdit->text()),
								sanitizeText(VM_Variable_message_panelUi.lineEdit_3->text()),
								sanitizeText(VM_Variable_message_panelUi.lineEdit_4->text()),

							};

							if (dataToWrite.size() != 4)
							{
								ccLog::Error(QString("Invalid column count: Expected 4, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "VM_Variable_message_panel.csv";
							/*QString fileName = "VM_Variable_message_panel.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to VM_Variable_message_panel CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open VM_Variable_message_panel CSV file for writing.");
							}

							QString intersectionCloudName = "VM_Variable_message_panel";
							intersectionCloud18 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud18 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud18)
							{
								intersectionCloud18 = new ccPointCloud();
								intersectionCloud18->setName(intersectionCloudName);
								intersectionCloud18->setGlobalShift(scale);

								if (!intersectionCloud18->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for VM_Variable_message_panel cloud.");
									delete intersectionCloud18;
									return;
								}

								intersectionCloud18->resizeTheRGBTable();
								intersectionCloud18->showColors(true);
								intersectionCloud18->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud18);
								/*m_associatedWin->addToOwnDB(intersectionCloud18, false);*/
								Original_cloud_data = intersectionCloud18;
							}

							if (!intersectionCloud18->reserve(intersectionCloud18->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in VM_Variable_message_panel cloud.");
								return;
							}

							intersectionCloud18->addPoint(P);
							intersectionCloud18->resizeTheRGBTable();
							intersectionCloud18->setPointColor(intersectionCloud18->size() - 1, ccColor::Rgb(150, 220, 255)); // blue
							Original_cloud_data = intersectionCloud18;
							Reference_Original_cloud_data = intersectionCloud18;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*	newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(150, 220, 255)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							VM_Variable_message_panel.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("VM_Variable_message_panel.csv", Assert_Count, false, false, false);

						});

					QObject::connect(VM_Variable_message_panelUi.cancelButton, &QPushButton::clicked, &VM_Variable_message_panel, &QDialog::reject);

					QObject::connect(VM_Variable_message_panelUi.CopyButton, &QPushButton::clicked, [=, &VM_Variable_message_panel]()
						{
							m_copiedValues_15.clear();

							m_copiedValues_15 << VM_Variable_message_panelUi.lineEdit->text();
							m_copiedValues_15 << VM_Variable_message_panelUi.lineEdit_3->text();

							QString copiedText = m_copiedValues_15.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(VM_Variable_message_panelUi.PasteButton, &QPushButton::clicked, [=, &VM_Variable_message_panel]()
						{
							QLineEdit* lineEdit = VM_Variable_message_panelUi.lineEdit;
							QLineEdit* lineEdit3 = VM_Variable_message_panelUi.lineEdit_3;

							if (m_copiedValues_15.size() < 2) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_15[0]); // lineEdit_2
							lineEdit3->setText(m_copiedValues_15[1]); // lineEdit_3

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_15.join(","));

						});

					VM_Variable_message_panel.exec();

					}
				else if (bVertical_reflector)
				{
					ccLog::Print("Entered into bVertical_reflector");
					original = false;
					m_active_bool = "bVertical_reflector";

					QDialog VL_Vertical_reflector;
					Ui::VL_Vertical_reflector VL_Vertical_reflectorUi{};
					VL_Vertical_reflectorUi.setupUi(&VL_Vertical_reflector);

					VL_Vertical_reflectorUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					VL_Vertical_reflectorUi.lineEdit_5->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
					{"VL_Description",VL_Vertical_reflectorUi.comboBox},
					{"VL_Margin",VL_Vertical_reflectorUi.comboBox_2},
					};

					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{

								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}

					QObject::connect(VL_Vertical_reflectorUi.okbutton, &QPushButton::clicked, [=, &VL_Vertical_reflector]()
						{
							QStringList dataToWrite = {
								sanitizeText(VL_Vertical_reflectorUi.lineEdit_2->text()),
								sanitizeText(VL_Vertical_reflectorUi.lineEdit->text()),
								VL_Vertical_reflectorUi.comboBox->currentText(),
								VL_Vertical_reflectorUi.comboBox_2->currentText(),
								sanitizeText(VL_Vertical_reflectorUi.lineEdit_4->text()),
								sanitizeText(VL_Vertical_reflectorUi.lineEdit_5->text()),

							};

							if (dataToWrite.size() != 6)
							{
								ccLog::Error(QString("Invalid column count: Expected 6, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "VL_Vertical_reflector.csv";
							/*QString fileName = "VL_Vertical_reflector.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to VL_Vertical_reflector CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open VL_Vertical_reflector CSV file for writing.");
							}

							QString intersectionCloudName = "VL_Vertical_reflector";
							intersectionCloud1 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud1 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud1)
							{
								intersectionCloud1 = new ccPointCloud();
								intersectionCloud1->setName(intersectionCloudName);
								intersectionCloud1->setGlobalShift(scale);

								if (!intersectionCloud1->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for VL_Vertical_reflector cloud.");
									delete intersectionCloud1;
									return;
								}

								intersectionCloud1->resizeTheRGBTable();
								intersectionCloud1->showColors(true);
								intersectionCloud1->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud1);
								/*m_associatedWin->addToOwnDB(intersectionCloud1, false);*/
								Original_cloud_data = intersectionCloud1;
							}

							if (!intersectionCloud1->reserve(intersectionCloud1->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in VL_Vertical_reflector cloud.");
								return;
							}

							intersectionCloud1->addPoint(P);
							intersectionCloud1->resizeTheRGBTable();
							intersectionCloud1->setPointColor(intersectionCloud1->size() - 1, ccColor::Rgb(0, 0, 255));
							Original_cloud_data = intersectionCloud1;
							Reference_Original_cloud_data = intersectionCloud1;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(0, 0, 255)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							VL_Vertical_reflector.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("VL_Vertical_reflector.csv", Assert_Count, false, false, false);

						});

					QObject::connect(VL_Vertical_reflectorUi.cancelButton, &QPushButton::clicked, &VL_Vertical_reflector, &QDialog::reject);

					QObject::connect(VL_Vertical_reflectorUi.CopyButton, &QPushButton::clicked, [=, &VL_Vertical_reflector]()
						{
							m_copiedValues_16.clear();

							m_copiedValues_16 << VL_Vertical_reflectorUi.lineEdit->text();
							m_copiedValues_16 << VL_Vertical_reflectorUi.comboBox->currentText();
							m_copiedValues_16 << VL_Vertical_reflectorUi.comboBox_2->currentText();
							m_copiedValues_16 << VL_Vertical_reflectorUi.lineEdit_4->text();

							QString copiedText = m_copiedValues_16.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});

					QObject::connect(VL_Vertical_reflectorUi.PasteButton, &QPushButton::clicked, [=, &VL_Vertical_reflector]()
						{
							QLineEdit* lineEdit = VL_Vertical_reflectorUi.lineEdit;
							QLineEdit* lineEdit4 = VL_Vertical_reflectorUi.lineEdit_4;

							QComboBox* comboBox = VL_Vertical_reflectorUi.comboBox;
							QComboBox* comboBox2 = VL_Vertical_reflectorUi.comboBox_2;

							if (m_copiedValues_16.size() < 4) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_16[0]); // lineEdit_2
							comboBox->setCurrentText(m_copiedValues_16[1]); // comboBox
							comboBox2->setCurrentText(m_copiedValues_16[2]); // comboBox_2
							lineEdit4->setText(m_copiedValues_16[3]); // lineEdit_3

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_16.join(","));

						});

					VL_Vertical_reflector.exec();
					}
				else if (bMilestones)
				{
					ccLog::Print("Entered into bMilestones");
					original = false;
					m_active_bool = "bMilestones";

					QDialog MS_Milestones;
					Ui::MS_Milestones MS_MilestonesUi{};
					MS_MilestonesUi.setupUi(&MS_Milestones);

					MS_MilestonesUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					MS_MilestonesUi.lineEdit_5->setText(formattedPoint);

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
					{"MS_Margin",MS_MilestonesUi.comboBox},
					};

					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{

								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}

					QObject::connect(MS_MilestonesUi.okbutton, &QPushButton::clicked, [=, &MS_Milestones]()
						{
							QStringList dataToWrite = {
								sanitizeText(MS_MilestonesUi.lineEdit_2->text()),
								sanitizeText(MS_MilestonesUi.lineEdit->text()),
								MS_MilestonesUi.comboBox->currentText(),
								sanitizeText(MS_MilestonesUi.lineEdit_3->text()),
								sanitizeText(MS_MilestonesUi.lineEdit_4->text()),
								sanitizeText(MS_MilestonesUi.lineEdit_5->text()),
							};

							if (dataToWrite.size() != 6)
							{
								ccLog::Error(QString("Invalid column count: Expected 6, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "MS_Milestones.csv";
							/*QString fileName = "MS_Milestones.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to MS_Milestones CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open MS_Milestones CSV file for writing.");
							}

							QString intersectionCloudName = "MS_Milestones";
							intersectionCloud2 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud2 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud2)
							{
								intersectionCloud2 = new ccPointCloud();
								intersectionCloud2->setName(intersectionCloudName);
								intersectionCloud2->setGlobalShift(scale);

								if (!intersectionCloud2->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for MS_Milestones cloud.");
									delete intersectionCloud2;
									return;
								}

								intersectionCloud2->resizeTheRGBTable();
								intersectionCloud2->showColors(true);
								intersectionCloud2->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud2);
								/*m_associatedWin->addToOwnDB(intersectionCloud2, false);*/
								Original_cloud_data = intersectionCloud2;
							}

							if (!intersectionCloud2->reserve(intersectionCloud2->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in MS_Milestones cloud.");
								return;
							}

							intersectionCloud2->addPoint(P);
							intersectionCloud2->resizeTheRGBTable();
							intersectionCloud2->setPointColor(intersectionCloud2->size() - 1, ccColor::Rgb(255, 127, 0)); // blue
							Original_cloud_data = intersectionCloud2;
							Reference_Original_cloud_data = intersectionCloud2;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(255, 127, 0)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							MS_Milestones.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("MS_Milestones.csv", Assert_Count, false, false, false);

						});

					QObject::connect(MS_MilestonesUi.cancelButton, &QPushButton::clicked, &MS_Milestones, &QDialog::reject);

					QObject::connect(MS_MilestonesUi.CopyButton, &QPushButton::clicked, [=, &MS_Milestones]()
						{
							m_copiedValues_17.clear();

							m_copiedValues_17 << MS_MilestonesUi.lineEdit->text();
							m_copiedValues_17 << MS_MilestonesUi.comboBox->currentText();
							m_copiedValues_17 << MS_MilestonesUi.lineEdit_3->text();
							m_copiedValues_17 << MS_MilestonesUi.lineEdit_4->text();

							QString copiedText = m_copiedValues_17.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(MS_MilestonesUi.PasteButton, &QPushButton::clicked, [=, &MS_Milestones]()
						{
							QLineEdit* lineEdit = MS_MilestonesUi.lineEdit;
							QComboBox* comboBox = MS_MilestonesUi.comboBox;
							QLineEdit* lineEdit3 = MS_MilestonesUi.lineEdit_3;
							QLineEdit* lineEdit4 = MS_MilestonesUi.lineEdit_4;

							if (m_copiedValues_17.size() < 4) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_17[0]); // lineEdit_2
							comboBox->setCurrentText(m_copiedValues_17[1]); // comboBox
							lineEdit3->setText(m_copiedValues_17[2]); // lineEdit_3
							lineEdit4->setText(m_copiedValues_17[3]);
							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_17.join(","));

						});

					MS_Milestones.exec();

					}
				else if (bVertical_Signs)
				{
					ccLog::Print("Entered into bVertical_Signs");
					original = false;

					m_active_bool = "bVertical_Signs";

					QDialog VS_Vertical_Signs;
					Ui::VS_Vertical_Signs VS_Vertical_SignsUi{};
					VS_Vertical_SignsUi.setupUi(&VS_Vertical_Signs);

					VS_Vertical_SignsUi.lineEdit_2->setText(QString::number(m_clickedPointIndex));
					VS_Vertical_SignsUi.lineEdit_6->setText(formattedPoint);

					distance1 = 0.0;
					distance2 = 0.0;
					distance3 = 0.0;
					distance4 = 0.0;

					auto sanitizeText = [](const QString& text) -> QString
						{
							return text.simplified(); // Removes extra spaces and newlines
						};

					QMap<QString, QComboBox*> comboBoxMap = {
					{"VS_Margin",VS_Vertical_SignsUi.comboBox_2},
					{"VS_Sense",VS_Vertical_SignsUi.comboBox_3},
					{"VS_Post_Type",VS_Vertical_SignsUi.comboBox_4},
					{"VS_Message_Type",VS_Vertical_SignsUi.comboBox_5},
					};

					for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
					{
						QString category = i.key();
						QComboBox* comboBox = i.value();

						if (categoryMap.contains(category))
						{
							comboBox->clear();
							comboBox->addItems(categoryMap[category]);

							QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
							if (comboBox->count() > 0)
							{

								comboBox->setCurrentIndex(0);
								emit comboBox->currentIndexChanged(comboBox->currentText());

							}

						}
						else
						{
							ccLog::Error(QString("Category %1 not found in file.").arg(category));

						}
					}

					QObject::connect(VS_Vertical_SignsUi.height1, &QToolButton::clicked, [=, &VS_Vertical_Signs]()
						{
							if (Stored_polyline)
							{
								newtargetWin->removeFromOwnDB(Stored_polyline);
								delete Stored_polyline;
								Stored_polyline = nullptr;
							}

							// Helper lambda to check if a field is empty or equals "SELECT" (case-insensitive)
							auto isEmptyOrSelect = [](const QString& text) -> bool {
								QString trimmed = text.trimmed();
								return trimmed.isEmpty() || trimmed.compare("SELECT", Qt::CaseInsensitive) == 0;
								};

							if (isEmptyOrSelect(VS_Vertical_SignsUi.lineEdit_7->text()))
							{
								QMessageBox::warning(&VS_Vertical_Signs,
									"Missing Fields",
									"Please fill in all mandatory fields (fields cannot be empty or 'SELECT') before saving.");
								return;
							}

							QStringList dataToWrite = {
								sanitizeText(VS_Vertical_SignsUi.lineEdit_2->text()),
								sanitizeText(VS_Vertical_SignsUi.lineEdit->text()),
								sanitizeText(VS_Vertical_SignsUi.lineEdit_7->text()),
								VS_Vertical_SignsUi.comboBox_2->currentText(),
								VS_Vertical_SignsUi.comboBox_3->currentText(),
								VS_Vertical_SignsUi.comboBox_4->currentText(),
								VS_Vertical_SignsUi.comboBox_5->currentText(),
								sanitizeText(VS_Vertical_SignsUi.lineEdit_3->text()),
								sanitizeText(VS_Vertical_SignsUi.lineEdit_4->text()),
								sanitizeText(VS_Vertical_SignsUi.lineEdit_5->text()),
								sanitizeText(VS_Vertical_SignsUi.lineEdit_6->text()),
							};

							lastColumnValue = dataToWrite.last();

							// Ensure exactly 9 columns before writing
							if (dataToWrite.size() != 11)
							{
								ccLog::Error(QString("Invalid column count: Expected 11, but got %1. Data not written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "VS_Vertical_Signs.csv";
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to VS_Vertical_Signs CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open VS_Vertical_Signs CSV file for writing.");
							}

							auto roundToTwoDecimals = [](double number, int decimalPlaces) -> double {
								double multiplier = std::pow(10, decimalPlaces);  // 10^decimalPlaces
								return std::round(number * multiplier) / multiplier;
								};

							// Split the last column value into X, Y, and Z
							QStringList coordinates = lastColumnValue.split(',');
							if (coordinates.size() == 3) // Ensure the value has exactly three components
							{
								double xRounded = roundToTwoDecimals(coordinates[0].trimmed().toDouble(), 3);
								double yRounded = roundToTwoDecimals(coordinates[1].trimmed().toDouble(), 3);
								double zRounded = roundToTwoDecimals(coordinates[2].trimmed().toDouble(), 3);

								LastX = QString::number(xRounded, 'f', 2);
								LastY = QString::number(yRounded, 'f', 2);
								LastZ = QString::number(zRounded, 'f', 2);

								ccLog::Print(QString("Extracted Coordinates: LastX = %1, LastY = %2, LastZ = %3")
									.arg(LastX)
									.arg(LastY)
									.arg(LastZ));
							}
							else
							{
								ccLog::Error("Last column value does not contain valid X, Y, Z coordinates.");
							}

							QString intersectionCloudName = "VS_Vertical_Signs";
							intersectionCloud7 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud7 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud7)
							{
								intersectionCloud7 = new ccPointCloud();
								intersectionCloud7->setName(intersectionCloudName);
								intersectionCloud7->setGlobalShift(scale);

								if (!intersectionCloud7->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for VS_Vertical_signs cloud.");
									delete intersectionCloud7;
									return;
								}

								intersectionCloud7->resizeTheRGBTable();
								intersectionCloud7->showColors(true);
								intersectionCloud7->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud7);
								/*m_associatedWin->addToOwnDB(intersectionCloud7, false);*/
								Original_cloud_data = intersectionCloud7;
							}

							if (!intersectionCloud7->reserve(intersectionCloud7->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in VS_Vertical_signs cloud.");
								return;
							}

							intersectionCloud7->addPoint(P);
							intersectionCloud7->resizeTheRGBTable();
							intersectionCloud7->setPointColor(intersectionCloud7->size() - 1, ccColor::Rgb(0, 255, 0)); // blue
							Original_cloud_data = intersectionCloud7;
							Reference_Original_cloud_data = intersectionCloud7;

							// Add to "Temp_Cloud" cloud in newtargetWin (if ID is 3)
							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(0, 255, 0)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
							}

							VS_Vertical_Signs.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("VS_Vertical_signs.csv", Assert_Count, false, false, false);

							addNew = true;
							dis1 = true;
							dis2 = false;
							dis3 = false;
							dis4 = false;
							bVertical_Signs = false;

						});

					QObject::connect(VS_Vertical_SignsUi.okbutton, &QPushButton::clicked, [=, &VS_Vertical_Signs]()
						{
							// Helper lambda to check if a field is empty or equals "SELECT" (case-insensitive)
							auto isEmptyOrSelect = [](const QString& text) -> bool {
								QString trimmed = text.trimmed();
								return trimmed.isEmpty() || trimmed.compare("SELECT", Qt::CaseInsensitive) == 0;
								};

							if (isEmptyOrSelect(VS_Vertical_SignsUi.lineEdit_7->text()))
							{
								QMessageBox::warning(&VS_Vertical_Signs,
									"Missing Fields",
									"Please fill in all mandatory fields (fields cannot be empty or 'SELECT') before saving.");
								return;
							}

							QStringList dataToWrite = {
								sanitizeText(VS_Vertical_SignsUi.lineEdit_2->text()),
								sanitizeText(VS_Vertical_SignsUi.lineEdit->text()),
								sanitizeText(VS_Vertical_SignsUi.lineEdit_7->text()),
								VS_Vertical_SignsUi.comboBox_2->currentText(),
								VS_Vertical_SignsUi.comboBox_3->currentText(),
								VS_Vertical_SignsUi.comboBox_4->currentText(),
								VS_Vertical_SignsUi.comboBox_5->currentText(),
								sanitizeText(VS_Vertical_SignsUi.lineEdit_3->text()),
								sanitizeText(VS_Vertical_SignsUi.lineEdit_4->text()),
								sanitizeText(VS_Vertical_SignsUi.lineEdit_5->text()),
								sanitizeText(VS_Vertical_SignsUi.lineEdit_6->text()),
							};

							if (dataToWrite.size() != 11)
							{
								ccLog::Error(QString("Invalid column count: Expected 11, but got %1. Data not		written.").arg(dataToWrite.size()));
								return; // Do not proceed with writing
							}

							QString fileName = selected_Path + "/" + "VS_Vertical_Signs.csv";
							/*QString fileName = "VS_Vertical_Signs.csv";*/
							QFile file(fileName);
							if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
							{
								QTextStream stream(&file);
								stream << dataToWrite.join(";") << "\n";
								file.close();
								ccLog::Print("Data saved to VS_Vertical_Signs CSV file.");
							}
							else
							{
								ccLog::Error("Failed to open VS_Vertical_Signs CSV file for writing.");
							}

							QString intersectionCloudName = "VS_Vertical_Signs";
							intersectionCloud7 = nullptr;

							for (unsigned i = 0; i < m_associatedWin->getOwnDB()->getChildrenNumber(); ++i)
							{
								ccHObject* child = m_associatedWin->getOwnDB()->getChild(i);
								if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == intersectionCloudName)
								{
									intersectionCloud7 = static_cast<ccPointCloud*>(child);
									break;
								}
							}

							if (!intersectionCloud7)
							{
								intersectionCloud7 = new ccPointCloud();
								intersectionCloud7->setName(intersectionCloudName);
								intersectionCloud7->setGlobalShift(scale);

								if (!intersectionCloud7->reserve(1000))
								{
									ccLog::Error("Failed to reserve memory for VS_Vertical_Signs cloud.");
									delete intersectionCloud7;
									return;
								}

								intersectionCloud7->resizeTheRGBTable();
								intersectionCloud7->showColors(true);
								intersectionCloud7->setPointSize(16);

								MainWindow::TheInstance()->addToDB(intersectionCloud7);
								/*m_associatedWin->addToOwnDB(intersectionCloud7, false);*/
								Original_cloud_data = intersectionCloud7;
							}

							if (!intersectionCloud7->reserve(intersectionCloud7->size() + 1))
							{
								ccLog::Error("Failed to reserve space for new point in VS_Vertical_Signs cloud.");
								return;
							}

							intersectionCloud7->addPoint(P);
							intersectionCloud7->resizeTheRGBTable();
							intersectionCloud7->setPointColor(intersectionCloud7->size() - 1, ccColor::Rgb(0, 255, 0)); // blue
							Original_cloud_data = intersectionCloud7;
							Reference_Original_cloud_data = intersectionCloud7;

							if (newtargetWin && newtargetWin->getUniqueID() == 3)
							{
								QString tempCloudName = "Temp_Cloud";
								ccPointCloud* tempCloud = nullptr;

								for (unsigned i = 0; i < newtargetWin->getOwnDB()->getChildrenNumber(); ++i)
								{
									ccHObject* child = newtargetWin->getOwnDB()->getChild(i);
									if (child && child->isA(CC_TYPES::POINT_CLOUD) && child->getName() == tempCloudName)
									{
										tempCloud = static_cast<ccPointCloud*>(child);
										break;
									}
								}

								if (!tempCloud)
								{
									tempCloud = new ccPointCloud();
									tempCloud->setName(tempCloudName);
									tempCloud->setGlobalShift(scale);

									if (!tempCloud->reserve(100))
									{
										ccLog::Error("Failed to reserve memory for Temp_Cloud.");
										delete tempCloud;
										return;
									}

									tempCloud->resizeTheRGBTable();
									tempCloud->showColors(true);
									tempCloud->setPointSize(16);

									MainWindow::TheInstance()->addToDB(tempCloud);
									/*newtargetWin->addToOwnDB(tempCloud, false);*/
									Temporary_cloud_data = tempCloud;
								}

								if (!tempCloud->reserve(tempCloud->size() + 1))
								{
									ccLog::Error("Failed to reserve space for new point in Temp_Cloud.");
									return;
								}

								tempCloud->addPoint(P);
								tempCloud->resizeTheRGBTable();
								tempCloud->setPointColor(tempCloud->size() - 1, ccColor::Rgb(0, 255, 0)); // blue

								newtargetWin->redraw();
								newtargetWin->refresh();

								// Add label to m_Win2
								if (m_Win2)
								{
									label = new cc2DLabel();
									label->addPickedPoint(cloud, pi.itemIndex);
									label->setVisible(true);
									label->setDisplayedIn2D(false);
									label->displayPointLegend(false);
									label->setCollapsed(true);
									m_Win2->addToOwnDB(label);
									m_Win2->redraw();
								}
							}

							if (m_associatedWin)
							{
								m_associatedWin->redraw();
								m_associatedWin->refresh();
							}

							VS_Vertical_Signs.accept();
							Original_Data_Cloud1 = true;
							countRowsInCSV("VS_Vertical_Signs.csv", Assert_Count, false, false, false);

						});

					QObject::connect(VS_Vertical_SignsUi.cancelButton, &QPushButton::clicked, &VS_Vertical_Signs, &QDialog::reject);

					QObject::connect(VS_Vertical_SignsUi.CopyButton, &QPushButton::clicked, [=, &VS_Vertical_Signs]()
						{
							m_copiedValues_18.clear();

							m_copiedValues_18 << VS_Vertical_SignsUi.lineEdit->text();
							m_copiedValues_18 << VS_Vertical_SignsUi.lineEdit_7->text();
							m_copiedValues_18 << VS_Vertical_SignsUi.comboBox_2->currentText();
							m_copiedValues_18 << VS_Vertical_SignsUi.comboBox_3->currentText();
							m_copiedValues_18 << VS_Vertical_SignsUi.comboBox_4->currentText();
							m_copiedValues_18 << VS_Vertical_SignsUi.comboBox_5->currentText();
							m_copiedValues_18 << VS_Vertical_SignsUi.lineEdit_3->text();
							m_copiedValues_18 << VS_Vertical_SignsUi.lineEdit_4->text();
							m_copiedValues_18 << VS_Vertical_SignsUi.lineEdit_5->text();

							QString copiedText = m_copiedValues_18.join(",");
							ccLog::Print("Copied values: " + copiedText);

						});
					QObject::connect(VS_Vertical_SignsUi.PasteButton, &QPushButton::clicked, [=, &VS_Vertical_Signs]()
						{
							QLineEdit* lineEdit = VS_Vertical_SignsUi.lineEdit;
							QLineEdit* lineEdit7 = VS_Vertical_SignsUi.lineEdit_7;
							QLineEdit* lineEdit3 = VS_Vertical_SignsUi.lineEdit_3;
							QLineEdit* lineEdit4 = VS_Vertical_SignsUi.lineEdit_4;
							QLineEdit* lineEdit5 = VS_Vertical_SignsUi.lineEdit_5;


							QComboBox* comboBox2 = VS_Vertical_SignsUi.comboBox_2;
							QComboBox* comboBox3 = VS_Vertical_SignsUi.comboBox_3;
							QComboBox* comboBox4 = VS_Vertical_SignsUi.comboBox_4;
							QComboBox* comboBox5 = VS_Vertical_SignsUi.comboBox_5;

							if (m_copiedValues_18.size() < 9) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
							{
								ccLog::Error("Not enough copied values to paste.");
								return;
							}

							lineEdit->setText(m_copiedValues_18[0]); // lineEdit_2
							lineEdit7->setText(m_copiedValues_18[1]);
							comboBox2->setCurrentText(m_copiedValues_18[2]); // comboBox_2
							comboBox3->setCurrentText(m_copiedValues_18[3]); // comboBox_3
							comboBox4->setCurrentText(m_copiedValues_18[4]); // comboBox_4
							comboBox5->setCurrentText(m_copiedValues_18[5]); // comboBox_5
							lineEdit3->setText(m_copiedValues_18[6]); // lineEdit_3
							lineEdit4->setText(m_copiedValues_18[7]); // lineEdit_4
							lineEdit5->setText(m_copiedValues_18[8]); // lineEdit_5

							// Optionally, you can log the pasted values
							ccLog::Print("Pasted values: " + m_copiedValues_18.join(","));

						});

					VS_Vertical_Signs.exec();
				}
				else if (ImageZoom)
				{
					try
					{
						// Logging rows for debugging
						for (const QStringList& row : dataList)
						{
							QString rowString = row.join(", ");
							//ccLog::Print(QString("Row: %1").arg(rowString));
						}

						pointCloud = nullptr;
						ccHObject* dbRoot = m_associatedWin->getSceneDB();
						if (dbRoot)
						{
							ccLog::Print("[DEBUG] DB root found with children count: " + QString::number(dbRoot->getChildrenNumber()));

							// Lambda function for searching for Points entity
							std::function<bool(ccHObject*)> searchForPointsEntity = [&](ccHObject* parent) {
								for (unsigned i = 0; i < parent->getChildrenNumber(); ++i)
								{
									ccHObject* child = parent->getChild(i);
									if (child)
									{
										ccLog::Print("[DEBUG] Child found: " + child->getName());

										if (child->getName() == "new_reference - Cloud")
										{
											ccLog::Print("[DEBUG] Entity 'Points' found.");
											pointsEntity = child; // Assign found entity
											return true;
										}

										// Recursive search
										if (searchForPointsEntity(child))
										{
											return true;
										}
									}
									else
									{
										ccLog::Error("[DEBUG] Null child encountered.");
									}
								}
								return false;
								};

							if (!searchForPointsEntity(dbRoot))
							{
								ccLog::Error("[DEBUG] Points entity not found in DB root.");
								return; // Exit early if no Points entity is found
							}

							// Search for a valid point cloud entity
							unsigned subChildCount = pointsEntity->getChildrenNumber();
							ccLog::Print("[DEBUG] Points entity has " + QString::number(subChildCount) + " subchildren.");

							for (unsigned j = 0; j < subChildCount; ++j)
							{
								ccHObject* subChild = pointsEntity->getChild(j);
								if (subChild)
								{
									ccLog::Print("[DEBUG] Subchild found: " + subChild->getName());

									if (auto subCloud = dynamic_cast<ccPointCloud*>(subChild))
									{
										ccLog::Print("[DEBUG] Subchild successfully cast to ccPointCloud.");
										pointCloud = subCloud;
										break;
									}
								}
								else
								{
									ccLog::Error("[DEBUG] Null subchild encountered.");
								}
							}

							if (pointCloud == nullptr)
							{
								ccLog::Print("[DEBUG] pointCloud is initially null.");
							}
							else
							{
								ccLog::Print("[DEBUG] pointCloud is not null. Its current name is: " + QString(pointCloud->getName()));
							}
							// Cast 'pointsEntity' to point cloud if not found in subchildren
							if (!pointCloud)
							{
								ccLog::Print("[DEBUG] Checking if Points entity is a ccPointCloud.");
								if (auto cloud = dynamic_cast<ccPointCloud*>(pointsEntity))
								{
									ccLog::Print("[DEBUG] Points entity successfully cast to ccPointCloud.");
									pointCloud = cloud;
									ccLog::Print(QString(" pointcloud name %1").arg(pointCloud->getName()));
								}
								else
								{
									ccLog::Error("[DEBUG] Failed to cast Points entity to ccPointCloud.");
								}
							}
						}
						else
						{
							ccLog::Error("[DEBUG] DB root is null.");
						}

						// Format picked point values
						QString pickedX = QString::number(GpointX, 'f', 0);
						QString pickedY = QString::number(GpointY, 'f', 0);
						QString pickedZ = QString::number(GpointZ, 'f', 3);

						ccLog::Print(QString("Picked point from shape file: %1, %2, %3").arg(pickedX).arg(pickedY).arg(pickedZ));

						bool matchFound = false;
						//QString currentView;

						// Search for matching row in the dataList
						for (const QStringList& row : dataList)
						{
							if (row.size() >= 6)
							{
								QString csvX = QString::number(row[3].toDouble(), 'f', 0);
								QString csvY = QString::number(row[4].toDouble(), 'f', 0);
								QString csvZ = QString::number(row[5].toDouble(), 'f', 3);

								if (csvX == pickedX && csvY == pickedY)// && csvZ == pickedZ)
								{
									currentView = row[0].trimmed();
									matchFound = true;
									ccLog::Print(QString("Match found. 0th column value: %1").arg(currentView));
									break;
								}
							}
						}

						if (matchFound)
						{
							for (const QStringList& row : dataList)
							{
								if (row.size() >= 6 && row[0].trimmed() == currentView)
								{
									ImageName = row[1].trimmed();
									ccLog::Print(QString("1st column value for current view %1: %2").arg(currentView).arg(ImageName));
									break;
								}
							}

							if (currentLabel != nullptr)
							{
								m_associatedWin->removeFromOwnDB(currentLabel);

								delete currentLabel;
								currentLabel = nullptr;
							}

							unsigned int pointIndex = currentView.toUInt();
							/*const CCVector3* pointCoordinates = pointCloud->getPoint(pointIndex);*/

							currentLabel = new cc2DLabel();
							currentLabel->addPickedPoint(pointCloud, pointIndex);
							currentLabel->setVisible(true);
							currentLabel->setName(QString::number(pi.itemIndex));
							currentLabel->setDisplayedIn2D(false);
							currentLabel->displayPointLegend(false);
							currentLabel->setCollapsed(true);

							m_associatedWin->addToOwnDB(currentLabel);
							m_associatedWin->redraw();

							ccLog::Print("Created new label at the picked point position.");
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
							//m_associatedWin->upd
							onZoomButtonClicked();

							exportPointsInsideBoundingBox(minCorner_1, maxCorner_1);

							/*CCVector3d cameraPos = m_associatedWin->getViewportParameters().getCameraCenter();
							cameraPos.x = cameraPos.x - 3;
							cameraPos.y = cameraPos.y + 2;
							cameraPos.z = cameraPos.z + 6;
							m_associatedWin->setCameraPos(cameraPos);*/

							/*if (newtargetWin)
							{
								CCVector3d cameraPos = newtargetWin->getViewportParameters().getCameraCenter();
								cameraPos.x = cameraPos.x - 1;
								cameraPos.y = cameraPos.y - 1;
								cameraPos.z = cameraPos.z + 8;
								newtargetWin->setCameraPos(cameraPos);
							}*/

							//if (newtargetWin)
							//{
							//	ccLog::Print("######################################");

							//	const ccViewportParameters& params = newtargetWin->getViewportParameters();
							//	cameraPos = params.getCameraCenter();
							//	ccLog::Print(QString("Camera Position Before Update in current view: (%1, %2, %3)")
							//		.arg(cameraPos.x)
							//		.arg(cameraPos.y)
							//		.arg(cameraPos.z));

							//	//// Modify the camera position
							//	//cameraPos.x -= 1;
							//	//cameraPos.y -= 1;
							//	//cameraPos.z += 8;

							//	//// Log the new camera position
							//	//ccLog::Print(QString("Camera Position After Update: (%1, %2, %3)")
							//	//	.arg(cameraPos.x)
							//	//	.arg(cameraPos.y)
							//	//	.arg(cameraPos.z));

							//	//// Apply the new position
							//	//newtargetWin->setCameraPos(cameraPos);
							//	//newtargetWin->redraw();

							//	//m_associatedWin->signalEmitter()->blockSignals(true);
							//	//m_associatedWin->setCameraPos(CCVector3d(m_ui->exDoubleSpinBox->value(),
							//	//	m_ui->eyDoubleSpinBox->value(),
							//	//	m_ui->ezDoubleSpinBox->value()));
							//	//m_associatedWin->signalEmitter()->blockSignals(false);

							//	//m_associatedWin->redraw();
							//}

							onZoomClicked();

							QString compleletepath = directoryPathName;
							ccLog::Print(QString("path %1.").arg(compleletepath));

							std::string pathFilename = "C:\\Temp\\Panorama.txt";
							std::string fullPath = compleletepath.toStdString() + "\\" + ImageName.toStdString();

							std::ofstream outfile(pathFilename, std::ios::trunc);
							if (outfile.is_open()) {
								outfile << fullPath;  // Write the full path to the file
								outfile.close();
								ccLog::Print("New text file created and directory path written successfully.");
							}
							else
							{
								ccLog::Error("Failed to create or open the text file.");
							}
						}
						else
						{
							if (currentLabel != nullptr)
							{
								m_associatedWin->removeFromOwnDB(currentLabel);
								delete currentLabel;
								currentLabel = nullptr;
							}

							// No match found, create label at previous index
							ccLog::Print("No match found for the picked point in the CSV, creating label at previous index.");

							unsigned int previousIndex = currentView.toUInt();
							ccLog::Print(QString("point index currentView to: %1").arg(previousIndex));

							const CCVector3* prevPointCoordinates = pointCloud->getPoint(previousIndex);

							float prevX = prevPointCoordinates->x;
							float prevY = prevPointCoordinates->y;
							float prevZ = prevPointCoordinates->z;

							ccLog::Print(QString("Point at previous index %1: (%2, %3, %4)").arg(previousIndex).arg(prevX, 0, 'f', 6).arg(prevY, 0, 'f', 6).arg(prevZ, 0, 'f', 6));

							currentLabel = new cc2DLabel();
							currentLabel->addPickedPoint(pointCloud, previousIndex);
							currentLabel->setVisible(true);
							currentLabel->setName(QString::number(previousIndex));
							currentLabel->setDisplayedIn2D(false);
							currentLabel->displayPointLegend(false);
							currentLabel->setCollapsed(true);

							m_associatedWin->addToOwnDB(currentLabel);
							m_associatedWin->redraw();

							// Pass index value to Increment/Decrement logic
							if (Decrement)
							{
								Increment = true;
							}
							else
							{
								Decrement = true;
							}
						}
					}
					catch (const std::exception& e)
					{
						ccLog::Error(QString("Exception caught: %1").arg(e.what()));
					}
					catch (...)
					{
						ccLog::Error("Unknown exception caught.");
					}
				}
				else if (addNewSphere)
				{
					ccLog::Print(QString("value inside the cloudpoint1 %1").arg(cloudpoint1->getName()));
					ccLog::Print(QString("the size of the temp cloud is %1").arg(Temporary_cloud_data->size()));
					const float buffer = 0.1f;

					bool matchFound = false;
					QString filename;
					ccColor::Rgb newColor;
					ccColor::Rgb Color;
					
					for (unsigned i = 0; i < Temporary_cloud_data->size(); ++i)
					{
						const CCVector3& pt = *Temporary_cloud_data->getPoint(i);

						if (std::abs(pt.x - pointX) <= buffer &&
							std::abs(pt.y - pointY) <= buffer &&
							std::abs(pt.z - pointZ) <= buffer)
						{
							matchedX1 = pt.x;
							matchedY1 = pt.y;
							matchedZ1 = pt.z;

							linecolor = Temporary_cloud_data->getPointColor(i);
							matchFound = true;
							break;
						}
					}

					if (matchFound)
					{
						moveSphere = true;
						addNewSphere = false;
						ccLog::Print(QString("Flag Status: addNewSphere = %1, moveSphere = %2").arg(addNewSphere).arg(moveSphere));
						return;
					}
					else
					{
						ccLog::Print("no reference match found");
					}

				}
				else if (moveSphere)
				{
					ccLog::Print("adding new sphere is activated");
					Reference_matchFound = true;

					A = QString::number(pointX, 'f', 6).toDouble();
					B = QString::number(pointY, 'f', 6).toDouble();
					C = QString::number(pointZ, 'f', 6).toDouble();

					E = QString::number(Pd.x, 'f', 6);
					F = QString::number(Pd.y, 'f', 6);
					G = QString::number(Pd.z, 'f', 6);

					if (linecolor.r == 0 && linecolor.g == 0 && linecolor.b == 255)
					{
						filename = "VL_Vertical_reflector.csv";
						newColor = ccColor::Rgb(0, 0, 255);
						//bVertical_reflector = true;
					}
					else if (linecolor.r == 255 && linecolor.g == 127 && linecolor.b == 0)
					{
						filename = "MS_Milestones.csv";
						newColor = ccColor::Rgb(255, 127, 0);
						//bMilestones = true;
					}
					else if (linecolor.r == 255 && linecolor.g == 255 && linecolor.b == 0)
					{
						filename = "AC_Access.csv";
						newColor = ccColor::Rgb(255, 255, 0);
						//bAccess = true;
					}
					else if (linecolor.r == 255 && linecolor.g == 204 && linecolor.b == 153)
					{
						filename = "EP_Extra_paved_area.csv";
						newColor = ccColor::Rgb(255, 204, 153);
						//bExtra_paved_area = true;
					}
					else if (linecolor.r == 255 && linecolor.g == 0 && linecolor.b == 0)
					{
						filename = "DS_Downspout.csv";
						newColor = ccColor::Rgb(255, 0, 0);
						//bDownspout = true;
					}
					else if (linecolor.r == 0 && linecolor.g == 255 && linecolor.b == 255)
					{
						filename = "HP_Horizontal_reflector_point.csv";
						newColor = ccColor::Rgb(0, 255, 255);
						//bHorizontal_reflector_point = true;
					}
					else if (linecolor.r == 0 && linecolor.g == 255 && linecolor.b == 0)
					{
						filename = "VS_Vertical_Signs.csv";
						newColor = ccColor::Rgb(0, 255, 0);
						//bVertical_Signs = true;
					}
					else if (linecolor.r == 255 && linecolor.g == 0 && linecolor.b == 255)
					{
						filename = "IS_Intersections.csv";
						newColor = ccColor::Rgb(255, 0, 255);
						//bIntersections = true;
					}
					else if (linecolor.r == 127 && linecolor.g == 127 && linecolor.b == 127)
					{
						filename = "LG_Traffic_lighting.csv";
						newColor = ccColor::Rgb(127, 127, 127);
						//bLighting = true;
					}
					else if (linecolor.r == 255 && linecolor.g == 187 && linecolor.b == 252)
					{
						filename = "LK_Links.csv";
						newColor = ccColor::Rgb(255, 187, 252);
						//bLinks = true;
					}
					else if (linecolor.r == 255 && linecolor.g == 0 && linecolor.b == 127)
					{
						filename = "OP_Overpass.csv";
						newColor = ccColor::Rgb(255, 0, 127);
						//bOverpass = true;
					}
					else if (linecolor.r == 153 && linecolor.g == 153 && linecolor.b == 0)
					{
						filename = "RC_Railway_crossing.csv";
						newColor = ccColor::Rgb(153, 153, 0);
						//bRailway_crossing = true;
					}
					else if (linecolor.r == 170 && linecolor.g == 0 && linecolor.b == 255)
					{
						filename = "RD_Roundabout.csv";
						newColor = ccColor::Rgb(170, 0, 255);
						//bRoundabout = true;
					}
					else if (linecolor.r == 255 && linecolor.g == 85 && linecolor.b == 127)
					{
						filename = "RP_Road_marking_point.csv";
						newColor = ccColor::Rgb(255, 85, 127);
						//bRoad_marking_point = true;
					}
					else if (linecolor.r == 173 && linecolor.g == 115 && linecolor.b == 173)
					{
						filename = "SS_Sign_support.csv";
						newColor = ccColor::Rgb(173, 115, 173);
						//bSign_support = true;
					}
					else if (linecolor.r == 170 && linecolor.g == 255 && linecolor.b == 0)
					{
						filename = "TC_Traffic_calming_elements.csv";
						newColor = ccColor::Rgb(170, 255, 0);
						//bTraffic_calming_elements = true;
					}
					else if (linecolor.r == 255 && linecolor.g == 190 && linecolor.b == 127)
					{
						filename = "TL_Traffic_lights.csv";
						newColor = ccColor::Rgb(255, 190, 127);
						//bTraffic_lights = true;
					}
					else if (linecolor.r == 150 && linecolor.g == 220 && linecolor.b == 255)
					{
						filename = "VM_Variable_message_panel.csv";
						newColor = ccColor::Rgb(150, 220, 255);
						//bVariable_message_panel = true;
					}
							
					Color = newColor;

					ccLog::Print(QString("Matched point at index with color (R: %2, G: %3, B: %4)")
						.arg(linecolor.r)
						.arg(linecolor.g)
						.arg(linecolor.b));

					if (Reference_matchFound)
					{
						double GX = matchedX1 - scaleX;
						double GY = matchedY1 - scaleY;
						double GZ = matchedZ1 - scaleZ;

						QString X = QString::number(GX, 'f', 6);
						QString Y = QString::number(GY, 'f', 6);
						QString Z = QString::number(GZ, 'f', 6);

						ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
						ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));

						ErrorFinding("Performing the removePointFromTempCloud while point shifting");
						ccLog::Print(QString("[before] cloud is present: %1, size %2").arg(Temporary_cloud_data->getName()).arg(Temporary_cloud_data->size()));
						removePointFromTempCloud(Temporary_cloud_data, matchedX1, matchedY1, matchedZ1);

						ErrorFinding("Performing the addPointToTempCloud while point shifting");

						ccLog::Print(QString("[after] cloud is present: %1, size %2").arg(Temporary_cloud_data->getName()).arg(Temporary_cloud_data->size()));

						addPointToTempCloud(Temporary_cloud_data, newColor, A, B, C);

						ccLog::Print(QString("[after adding] cloud is present: %1, size %2").arg(Temporary_cloud_data->getName()).arg(Temporary_cloud_data->size()));

						ErrorFinding("completed the addPointToTempCloud while point shifting");

						if (Original_cloud_data != nullptr)
						{
							ccLog::Print("Original cloud data is not nullllll pointed");
							//ccLog::Print(QString("[before] cloud is present: %1, size %2").arg(Original_cloud_data->getName()).arg(Original_cloud_data->size()));
						}
						else
						{
							ccLog::Print("Original cloud data is null pointed");
						}

						ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

						ErrorFinding("Original_cloud_data assigned");
						ErrorFinding("originalcloud is present");
						ErrorFinding("Performing the removePointFromOriginalCloud while point shifting");
						ccLog::Print(QString("[before] cloud is present: %1, size %2").arg(Original_cloud_data->getName()).arg(Original_cloud_data->size()));

						removePointFromOriginalCloud(Original_cloud_data, matchedX1, matchedY1, matchedZ1);

						
						/*if (originalCloudCast && originalCloudCast->size() >= 0)
						{
							ErrorFinding("found the original cloud while ** through open match dialog");
							QString cloudName = Original_cloud_data->getName();
							ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
							removePointFromOriginalCloud(Original_cloud_data, matchedX1, matchedY1, matchedZ1);
						}
						{
							ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
						}*/

						ErrorFinding("Performing the addPointToOriginalCloud while point shifting");
						addPointToOriginalCloud(Original_cloud_data, Color, A, B, C);
						ccLog::Print(QString("[after adding] cloud is present: %1, size %2").arg(Original_cloud_data->getName()).arg(Original_cloud_data->size()));
						ErrorFinding("completed the addPointToTempCloud while point shifting");

						compareNewSphereWithCSV(filename, X, Y, Z, E, F, G, m_clickedPointIndex);
						Reference_matchFound = false;
						/*moveSphere = false;*/
					}
					else
					{
						ccLog::Print("no match to shift the point fone position to another");
					}

				}
				else if (GoogleMap)
				{
					ccLog::Print("entering into Google");
					// Example UTM coordinates (replace with actual user inputs)
					int utmZone = 30; // UTM Zone
					double utmX = GpointX; // UTM X coordinate
					double utmY = GpointY; // UTM Y coordinate

					// Convert UTM to latitude and longitude
					double latitude = UTMToLatitude(utmZone, utmX, utmY);
					double longitude = UTMToLongitude(utmZone, utmX, utmY);

					//Create the Street View URL with the specific coordinates
					QString googleMapUrl = QString("https://www.google.com/maps?q=&layer=c&cbll=%1,%2")
						.arg(latitude, 0, 'f', 8)  // format latitude with 8 decimal places
						.arg(longitude, 0, 'f', 8); // format longitude with 8 decimal places

					// Log the generated URL
					ccLog::Print(QString("Generated Google Maps URL: %1").arg(googleMapUrl));

					// Open the URL in the default web browser
					QDesktopServices::openUrl(QUrl(googleMapUrl));

					/*cc2DLabel* label = nullptr;

					label = new cc2DLabel();
					label->addPickedPoint(cloud, pi.itemIndex);
					label->setVisible(true);
					label->setName(QString::number(pi.itemIndex));
					label->setDisplayedIn2D(false);
					label->displayPointLegend(false);
					label->setCollapsed(true);*/

					m_associatedWin->addToOwnDB(label);
					m_associatedWin->refresh();
					m_associatedWin->redraw();

					return;
				}
				else if (Z_value)
				{
					ErrorFinding("Entered into selection of the 2nd point to find the distance _ 2");

					ccLog::Print(QString("value inside the cloudpoint1 %1").arg(cloudpoint1->getName()));
					ccLog::Print(QString("the size of the temp cloud is %1").arg(Temporary_cloud_data->size()));
					const float buffer = 0.1f;

					bool matchFound = false;
					QString filename;
					ccColor::Rgb newColor;
					ccColor::Rgb Color;
					double matchedX;
					double matchedY;
					double matchedZ;

					for (unsigned i = 0; i < Temporary_cloud_data->size(); ++i)
					{
						const CCVector3& pt = *Temporary_cloud_data->getPoint(i);

						if (std::abs(pt.x - pointX) <= buffer &&
							std::abs(pt.y - pointY) <= buffer &&
							std::abs(pt.z - pointZ) <= buffer)
						{
							matchedX = pt.x;
							matchedY = pt.y;
							matchedZ = pt.z;

							ccColor::Rgba linecolor = Temporary_cloud_data->getPointColor(i);

							if (linecolor.r == 0 && linecolor.g == 0 && linecolor.b == 255) {
								filename = "VL_Vertical_reflector.csv";
								if (original)
								{
									Original_cloud_data = newCloud;
									Reference_Original_cloud_data = newCloud;
								}
								else
								{
									Original_cloud_data = intersectionCloud1;
									Reference_Original_cloud_data = intersectionCloud1;
								}
								newColor = ccColor::Rgb(0, 0, 255);
								bVertical_reflector = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 127 && linecolor.b == 0) {
								filename = "MS_Milestones.csv";
								if (original)
								{
									Original_cloud_data = newCloud;
									Reference_Original_cloud_data = newCloud;
								}
								else
								{
									Original_cloud_data = intersectionCloud2;
									Reference_Original_cloud_data = intersectionCloud2;
								}
								newColor = ccColor::Rgb(255, 127, 0);
								bMilestones = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 255 && linecolor.b == 0) {
								filename = "AC_Access.csv";
								if (original)
								{
									Original_cloud_data = newCloud;
									Reference_Original_cloud_data = newCloud;
								}
								else
								{
									Original_cloud_data = intersectionCloud3;
									Reference_Original_cloud_data = intersectionCloud3;
								}
								newColor = ccColor::Rgb(255, 255, 0);
								bAccess = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 255 && linecolor.b == 255) {
								filename = "EP_Extra_paved_area.csv";
								if (original)
								{
									Original_cloud_data = newCloud;
									Reference_Original_cloud_data = newCloud;
								}
								else
								{
									Original_cloud_data = intersectionCloud4;
									Reference_Original_cloud_data = intersectionCloud4;
								}
								newColor = ccColor::Rgb(255, 255, 255);
								bExtra_paved_area = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 0 && linecolor.b == 0) {
								filename = "DS_Downspout.csv";
								if (original)
								{
									Original_cloud_data = newCloud;
									Reference_Original_cloud_data = newCloud;
								}
								else
								{
									Original_cloud_data = intersectionCloud5;
									Reference_Original_cloud_data = intersectionCloud5;
								}
								newColor = ccColor::Rgb(255, 0, 0);
								bDownspout = true;
							}
							else if (linecolor.r == 0 && linecolor.g == 255 && linecolor.b == 255)
							{
								filename = "HP_Horizontal_reflector_point.csv";
								if (original)
								{
									Original_cloud_data = newCloud;
									Reference_Original_cloud_data = newCloud;
								}
								else
								{
									Original_cloud_data = intersectionCloud6;
									Reference_Original_cloud_data = intersectionCloud6;
								}
								newColor = ccColor::Rgb(0, 255, 255);
								bHorizontal_reflector_point = true;
							}
							else if (linecolor.r == 0 && linecolor.g == 255 && linecolor.b == 0) {
								filename = "VS_Vertical_Signs.csv";
								if (original)
								{
									Original_cloud_data = newCloud;
									Reference_Original_cloud_data = newCloud;
								}
								else
								{
									Original_cloud_data = intersectionCloud7;
									Reference_Original_cloud_data = intersectionCloud7;
								}
								newColor = ccColor::Rgb(0, 255, 0);
								bVertical_Signs = true;
							}
							else if (linecolor.r == 255 && linecolor.g == 0 && linecolor.b == 255)
							{
								filename = "IS_Intersections.csv";
								if (original)
								{
									Original_cloud_data = newCloud;
									Reference_Original_cloud_data = newCloud;
								}
								else
								{
									Original_cloud_data = intersectionCloud8;
									Reference_Original_cloud_data = intersectionCloud8;
								}
								newColor = ccColor::Rgb(255, 0, 255);
								bIntersections = true;
							}
						else if (linecolor.r == 127 && linecolor.g == 127 && linecolor.b == 127)
						{
								filename = "LG_Traffic_lighting.csv";
								if (original)
								{
									Original_cloud_data = newCloud;
									Reference_Original_cloud_data = newCloud;
								}
								else
								{
									Original_cloud_data = intersectionCloud9;
									Reference_Original_cloud_data = intersectionCloud9;
								}
								newColor = ccColor::Rgb(127, 127, 127);
								bLighting = true;
							}
						else if (linecolor.r == 255 && linecolor.g == 187 && linecolor.b == 252)
						{
								filename = "LK_Links.csv";
								if (original)
								{
									Original_cloud_data = newCloud;
									Reference_Original_cloud_data = newCloud;
								}
								else
								{
									Original_cloud_data = intersectionCloud10;
									Reference_Original_cloud_data = intersectionCloud10;
								}
								newColor = ccColor::Rgb(255, 187, 252);
								bLinks = true;
							}
						else if (linecolor.r == 255 && linecolor.g == 0 && linecolor.b == 127)
						{
								filename = "OP_Overpass.csv";
								if (original)
								{
									Original_cloud_data = newCloud;
									Reference_Original_cloud_data = newCloud;
								}
								else
								{
									Original_cloud_data = intersectionCloud11;
									Reference_Original_cloud_data = intersectionCloud11;
								}
								newColor = ccColor::Rgb(255, 0, 127);
								bOverpass = true;
						}

						else if (linecolor.r == 153 && linecolor.g == 153 && linecolor.b == 0)
						{
							filename = "RC_Railway_crossing.csv";
							if (original)
							{
								Original_cloud_data = newCloud;
								Reference_Original_cloud_data = newCloud;
							}
							else
							{
								Original_cloud_data = intersectionCloud12;
								Reference_Original_cloud_data = intersectionCloud12;
							}
							newColor = ccColor::Rgb(153, 153, 0);
							bRailway_crossing = true;
						}
						else if (linecolor.r == 170 && linecolor.g == 0 && linecolor.b == 255)
						{
							filename = "RD_Roundabout.csv";
							if (original)
							{
								Original_cloud_data = newCloud;
								Reference_Original_cloud_data = newCloud;
							}
							else
							{
								Original_cloud_data = intersectionCloud13;
								Reference_Original_cloud_data = intersectionCloud13;
							}
							newColor = ccColor::Rgb(170, 0, 255);
							bRoundabout = true;
						}
						else if (linecolor.r == 255 && linecolor.g == 85 && linecolor.b == 127)
						{
							filename = "RP_Road_marking_point.csv";
							if (original)
							{
								Original_cloud_data = newCloud;
								Reference_Original_cloud_data = newCloud;
							}
							else
							{
								Original_cloud_data = intersectionCloud14;
								Reference_Original_cloud_data = intersectionCloud14;
							}
							newColor = ccColor::Rgb(255, 85, 127);
							bRoad_marking_point = true;
						}
						else if (linecolor.r == 173 && linecolor.g == 115 && linecolor.b == 173)
						{
							filename = "SS_Sign_support.csv";
							if (original)
							{
								Original_cloud_data = newCloud;
								Reference_Original_cloud_data = newCloud;
							}
							else
							{
								Original_cloud_data = intersectionCloud15;
								Reference_Original_cloud_data = intersectionCloud15;
							}
							newColor = ccColor::Rgb(173, 115, 173);
							bSign_support = true;
						}
						else if (linecolor.r == 170 && linecolor.g == 255 && linecolor.b == 0)
						{
							filename = "TC_Traffic_calming_elements.csv";
							if (original)
							{
								Original_cloud_data = newCloud;
								Reference_Original_cloud_data = newCloud;
							}
							else
							{
								Original_cloud_data = intersectionCloud16;
								Reference_Original_cloud_data = intersectionCloud16;
							}
							newColor = ccColor::Rgb(170, 255, 0);
							bTraffic_calming_elements = true;
						}
						else if (linecolor.r == 255 && linecolor.g == 190 && linecolor.b == 127)
						{
							filename = "TL_Traffic_lights.csv";
							if (original)
							{
								Original_cloud_data = newCloud;
								Reference_Original_cloud_data = newCloud;
							}
							else
							{
								Original_cloud_data = intersectionCloud17;
								Reference_Original_cloud_data = intersectionCloud17;
							}
							newColor = ccColor::Rgb(255, 190, 127);
							bTraffic_lights = true;
						}
						else if (linecolor.r == 150 && linecolor.g == 220 && linecolor.b == 255)
						{
							filename = "VM_Variable_message_panel.csv";
							if (original)
							{
								Original_cloud_data = newCloud;
								Reference_Original_cloud_data = newCloud;
							}
							else
							{
								Original_cloud_data = intersectionCloud18;
								Reference_Original_cloud_data = intersectionCloud18;
							}
							newColor = ccColor::Rgb(150, 220, 255);
							bVariable_message_panel = true;
						}

							Color = newColor;

							ccLog::Print(QString("Matched point at index %1 with color (R: %2, G: %3, B: %4)")
								.arg(i)
								.arg(linecolor.r)
								.arg(linecolor.g)
								.arg(linecolor.b));

							matchFound = true;
							break;
						}
						else
						{
							ccLog::Print("no match found");
						}
					}

					if (matchFound)
					{
						double GX = matchedX - scaleX;
						double GY = matchedY - scaleY;
						double GZ = matchedZ - scaleZ;

						QString X = QString::number(GX, 'f', 6);
						QString Y = QString::number(GY, 'f', 6);
						QString Z = QString::number(GZ, 'f', 6);

						QDialog Z_Value_Evaluation;
						Ui::Z_Value_Evaluation Z_Value_EvaluationUi{};
						Z_Value_EvaluationUi.setupUi(&Z_Value_Evaluation);

						QObject::connect(Z_Value_EvaluationUi.okbutton, &QPushButton::clicked, [=, &Z_Value_Evaluation]()
							{
								ccLog::Print("entered into the ui form designed to replace the z value");
								QString TextValue = Z_Value_EvaluationUi.lineEdit->text();
								ccLog::Print(QString("value %1").arg(TextValue));
								compareSphereWithCSVAndUpdateZ_Value(filename, X, Y, Z, TextValue);

								ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
								ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));

								ErrorFinding("Performing the removePointFromTempCloud while Z_value_evaluation 1");
								ccLog::Print(QString("[before] cloud is present: %1, size %2")
									.arg(Temporary_cloud_data->getName()).arg(Temporary_cloud_data->size()));
								removePointFromTempCloud(Temporary_cloud_data, matchedX, matchedY, matchedZ);

								ErrorFinding("Performing the addPointToTempCloud while Z_value_evaluation");
								ccLog::Print(QString("[after] cloud is present: %1, size %2").arg(Temporary_cloud_data->getName()).arg(Temporary_cloud_data->size()));
								addPointToTempCloud(Temporary_cloud_data, newColor, A, B, C);
								ccLog::Print(QString("[after adding] cloud is present: %1, size %2").arg(Temporary_cloud_data->getName()).arg(Temporary_cloud_data->size()));
								ErrorFinding("completed the addPointToTempCloud while Z_value_evaluation");

								ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);
								ErrorFinding("Original_cloud_data assigned in Z_value_evaluation");

								if (originalCloudCast && originalCloudCast->size() >= 0)
								{
									ErrorFinding("originalcloud is present Z_value_evaluation");
									QString cloudName = originalCloudCast->getName();
									ccLog::Print(QString("[DEBUG] Original cloud is present: %1").arg(cloudName));
									ErrorFinding("Performing the removePointFromOriginalCloud while Z_value_evaluation");
									ccLog::Print(QString("[before] cloud is present: %1, size %2").arg(originalCloudCast->getName()).arg(originalCloudCast->size()));
									removePointFromOriginalCloud(originalCloudCast, matchedX, matchedY, matchedZ);

									ErrorFinding("Performing the addPointToOriginalCloud while Z_value_evaluation");

									ccPointCloud* originalCast = dynamic_cast<ccPointCloud*>(Reference_Original_cloud_data);
									if (originalCast && originalCast->size() >= 0)
									{
										ErrorFinding("Performing the addPointToOriginalCloud while Z_value_evaluation @@@ ###");
										addPointToOriginalCloud(originalCast, Color, A, B, C);
										ErrorFinding("finished adding the new point to ORIGINAL CLOUD in Z_value_evaluation");
									}
									else
									{
										ccLog::Print("the original_cloud is not updated");
									}
								}
								else
								{
									ccLog::Print("[DEBUG] Original cloud is NULL, invalid cast, or empty — skipping removal.");
								}

								Z_Value_Evaluation.accept();
							});
						QObject::connect(Z_Value_EvaluationUi.cancel, &QPushButton::clicked, &Z_Value_Evaluation, &QDialog::reject);

						Z_Value_Evaluation.exec();


					}
					else
					{
						ccLog::Print("no match to shift the point fone position to another");
					}
				}
				else if (addNew)
				{
					ErrorFinding("Entered into selection of the 1st point to find the distance @ 1");
					ccLog::Print("adding new point to the distance finding button");
					ccLog::Print(QString("The List m_pickedPoints size contains %1").arg(m_pickedPoints.size()));
					m_pickedPoints.clear();    // Optionally clear the picked points list
					ccLog::Print(QString("After clearing the befor adding the 1st point List m_pickedPoints size contains %1").arg(m_pickedPoints.size()));

					CCVector3 pickedPoint = P;
					m_pickedPoints.push_back(pickedPoint);

					ErrorFinding("Entered into selection of the 1st point to find the distance @ 3");
					ccLog::Print(QString("Picked Point: [%1, %2, %3]")
						.arg(Pd.x)
						.arg(Pd.y)
						.arg(Pd.z));

					move = true;
					addNew = false;
				}
				else if (move)
				{
					ErrorFinding("Entered into selection of the 2nd point to find the distance _ 1");
					ccLog::Print("adding 2nd new point to the distance finding button");
					ccLog::Print(QString("The List m_pickedPoints size contains %1").arg(m_pickedPoints.size()));

					CCVector3 pickedPoint = P;
					m_pickedPoints.push_back(pickedPoint);

					ErrorFinding("Entered into selection of the 2nd point to find the distance _ 2");
					ccLog::Print(QString("Picked Point: [%1, %2, %3]")
						.arg(Pd.x)
						.arg(Pd.y)
						.arg(Pd.z));

					if (m_pickedPoints.size() == 2)
					{
						ErrorFinding("Entered into selection of the 2nd point to find the distance _ 3");
						ccLog::Print(QString("After clearing the  List m_pickedPoints size contains @@@@ %1").arg(m_pickedPoints.size()));
						// If two points are selected, calculate the distance
						Distance();
						ErrorFinding("Entered into selection of the 2nd point to find the distance _ 4");
						m_pickedPoints.clear();    // Optionally clear the picked points list
						ccLog::Print(QString("After clearing the  List m_pickedPoints size contains %1").arg(m_pickedPoints.size()));

					}
					else
					{
						ccLog::Print(QString("The List m_pickedPoints size is not equal to 2 but contains %1").arg(m_pickedPoints.size()));
					}

					QString fileName;
					if (m_active_bool == "bVertical_reflector")
					{
						bVertical_reflector = true;
						fileName = "VL_Vertical_reflector.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bMilestones")
					{
						bMilestones = true;
						fileName = "MS_Milestones.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bAccess")
					{
						bAccess = true;
						fileName = "AC_Access.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bExtra_paved_area")
					{
						bExtra_paved_area = true;
						fileName = "EP_Extra_paved_area.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bDownspout")
					{
						bDownspout = true;
						fileName = "DS_Downspout.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bHorizontal_reflector_point")
					{
						bHorizontal_reflector_point = true;
						fileName = "HP_Horizontal_reflector_point.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bVertical_Signs")
					{
						bVertical_Signs = true;
						fileName = "VS_Vertical_Signs.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bIntersections")
					{
						bIntersections = true;
						fileName = "IS_Intersections.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bLighting")
					{
						bLighting = true;
						fileName = "LG_Traffic_lighting.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bLinks")
					{
						bLinks = true;
						fileName = "LK_Links.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bOverpass")
					{
						bOverpass = true;
						fileName = "OP_Overpass.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bRailway_crossing")
					{
						bRailway_crossing = true;
						fileName = "RC_Railway_crossing.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bRoundabout")
					{
						bRoundabout = true;
						fileName = "RD_Roundabout.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bRoad_marking_point")
					{
						bRoad_marking_point = true;
						fileName = "RP_Road_marking_point.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bSign_support")
					{
						bSign_support = true;
						fileName = "SS_Sign_support.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bTraffic_calming_elements")
					{
						bTraffic_calming_elements = true;
						fileName = "TC_Traffic_calming_elements.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bTraffic_lights")
					{
						bTraffic_lights = true;
						fileName = "TL_Traffic_lights.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else if (m_active_bool == "bVariable_message_panel")
					{
						bVariable_message_panel = true;
						fileName = "VM_Variable_message_panel.csv";
						ccLog::Print(QString("filename is %1").arg(fileName));
					}
					else
					{
						ccLog::Print("no file name is passed to compare the values");
					}

					move = false;

					compareSphereWithCSV(fileName, LastX, LastY, LastZ);
					ErrorFinding("Entered into selection of the 2nd point to find the distance _ 5");
					//compareUpdatedSphereWithCSV(fileName, LastX, LastY, LastZ);
				}
				else
				{
					processPickedPoint(pi);
				}
			}
		}
	}
	
}

void ccPointPickingGenericInterface::onZoomClicked()
{
	if (!newtargetWin)
		return;

	if (m_currentBoundingBox1)
	{
		newtargetWin->removeFromOwnDB(m_currentBoundingBox1);
		m_currentBoundingBox1 = nullptr;
	}

	CCVector3 minCorner1(m_selectedX - 1.5, m_selectedY - 1.5, m_selectedZ - 1.5);
	CCVector3 maxCorner1(m_selectedX + 1.5, m_selectedY + 1.5, m_selectedZ + 1.5);

	// Create the bounding box and add it to the display
	ccBox* boundingBox1 = new ccBox(maxCorner1 - minCorner1, nullptr, "Bounding Box");
	ccGLMatrix boxTrans1;
	boxTrans1.setTranslation((minCorner1 + maxCorner1) / 2.0);
	boundingBox1->setGLTransformation(boxTrans1);

	boundingBox1->setColor(ccColor::green);
	boundingBox1->showWired(true);
	boundingBox1->showNormals(false);

	boundingBox1->setVisible(false);
	boundingBox1->setDisplay(newtargetWin);

	m_currentBoundingBox1 = boundingBox1;

	newtargetWin->addToOwnDB(boundingBox1);
	newtargetWin->redraw();

	zoomBox(minCorner1, maxCorner1);
}

void ccPointPickingGenericInterface::zoomBox(const CCVector3& minCorner, const CCVector3& maxCorner)
{
	ccGLWindowInterface* win1 = newtargetWin;
	if (!win1) return;

	// Create a bounding box object from the min and max corners
	ccBBox box(minCorner, maxCorner, true);

	win1->updateConstellationCenterAndZoom(&box);
	win1->redraw();
}

void ccPointPickingGenericInterface::zoomToBoundingBox(const CCVector3& minCorner, const CCVector3& maxCorner)
{
	ccGLWindowInterface* win = m_associatedWin;
	if (!win) return;

	// Create a bounding box object from the min and max corners
	ccBBox box(minCorner, maxCorner, true);

	// Perform zoom
	win->updateConstellationCenterAndZoom(&box);
	win->redraw();
}

void ccPointPickingGenericInterface::onZoomButtonClicked()
{
	if (!m_associatedWin)
		return;

	if (m_currentBoundingBox)
	{
		m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
		m_currentBoundingBox = nullptr;
		m_associatedWin->redraw();
	}

	// Create a bounding box around the selected coordinates
	CCVector3 minCorner(m_selectedX - 15.5, m_selectedY - 15.5, m_selectedZ - 15.5);
	CCVector3 maxCorner(m_selectedX + 15.5, m_selectedY + 15.5, m_selectedZ + 15.5);

	CCVector3d globalShift(scaleX, scaleY, scaleZ);

	CCVector3 globalminCorner(
		static_cast<float>(minCorner.x - globalShift.x),
		static_cast<float>(minCorner.y - globalShift.y),
		static_cast<float>(minCorner.z - globalShift.z)
	);

	CCVector3 globalmaxCorner(
		static_cast<float>(maxCorner.x - globalShift.x),
		static_cast<float>(maxCorner.y - globalShift.y),
		static_cast<float>(maxCorner.z - globalShift.z)
	);

	CCVector3 min(m_selectedX - 25.5, m_selectedY - 25.5, m_selectedZ - 25.5);
	CCVector3 max(m_selectedX + 25.5, m_selectedY + 25.5, m_selectedZ + 25.5);

	minCorner_1 = min;
	maxCorner_1 = max;

	ccLog::Print(QString("MinCorner value is (%1, %2, %3)").arg(minCorner_1.x)
		.arg(minCorner_1.y)
		.arg(minCorner_1.z));

	ccLog::Print(QString("MaxCorner value is (%1, %2, %3)").arg(maxCorner_1.x)
		.arg(maxCorner_1.y)
		.arg(maxCorner_1.z));

	// Create the bounding box and add it to the display
	ccBox* boundingBox = new ccBox(maxCorner - minCorner, nullptr, "Bounding Box");
	ccGLMatrix boxTrans;
	boxTrans.setTranslation((minCorner + maxCorner) / 2.0);
	boundingBox->setGLTransformation(boxTrans);

	boundingBox->setColor(ccColor::green);
	boundingBox->showWired(true);
	boundingBox->showNormals(false);

	boundingBox->setVisible(false);
	boundingBox->setDisplay(m_associatedWin);

	m_BoundingBox = boundingBox;
	m_currentBoundingBox = boundingBox;

	m_associatedWin->addToOwnDB(boundingBox);
	m_associatedWin->redraw();

	zoomToBoundingBox(minCorner, maxCorner);
}

bool ccPointPickingGenericInterface::validateSceneDatabase()
{
	if (!m_associatedWin || !m_associatedWin->getSceneDB())
	{
		ccLog::Error("No associated 3D view or database root found.");
		return false;
	}
	return true;
}

void ccPointPickingGenericInterface::CreateSpherefromSavedCsvFile()
{
	ErrorFinding("START: CREATE SPHERE FROM SAVED CSV");

	QStringList csvFileNames = {
		"AC_Access.csv",
		"EP_Extra_paved_area.csv",
		"DS_Downspout.csv",
		"HP_Horizontal_reflector_point.csv",
		"VS_Vertical_Signs.csv",
		"IS_Intersections.csv",
		"LG_Traffic_lighting.csv",
		"LK_Links.csv",
		"OP_Overpass.csv",
		"RC_Railway_crossing.csv",
		"RD_Roundabout.csv",
		"RP_Road_marking_point.csv",
		"SS_Sign_support.csv",
		"TC_Traffic_calming_elements.csv",
		"TL_Traffic_lights.csv",
		"VM_Variable_message_panel.csv",
		"VL_Vertical_reflector.csv",
		"MS_Milestones.csv"
		
	};

	QDir selectedDir(selected_Path);
	QStringList foundFiles = selectedDir.entryList(csvFileNames, QDir::Files);

	// Create one common cloud
	ccPointCloud* tempCloud = new ccPointCloud("Temp_Cloud");
	tempCloud->setGlobalShift(scale);
	if (!tempCloud->reserve(10000))
	{
		QMessageBox::critical(this, tr("Memory Error"), tr("Failed to reserve space for point cloud."));
		delete tempCloud;
		return;
	}
	tempCloud->showColors(true);
	tempCloud->setPointSize(14);
	tempCloud->enableTempColor(false);
	tempCloud->reserveTheRGBTable();

	// Define the global shift
	CCVector3d globalShift(scaleX, scaleY, scaleZ);
	CCVector3 globalminCorner(
		static_cast<float>(minCorner_1.x - globalShift.x),
		static_cast<float>(minCorner_1.y - globalShift.y),
		static_cast<float>(minCorner_1.z - globalShift.z)
	);

	CCVector3 globalmaxCorner(
		static_cast<float>(maxCorner_1.x - globalShift.x),
		static_cast<float>(maxCorner_1.y - globalShift.y),
		static_cast<float>(maxCorner_1.z - globalShift.z)
	);

	ccLog::Print(QString("Global min corner: (%1, %2, %3)")
		.arg(globalminCorner.x).arg(globalminCorner.y).arg(globalminCorner.z));
	ccLog::Print(QString("Global max corner: (%1, %2, %3)")
		.arg(globalmaxCorner.x).arg(globalmaxCorner.y).arg(globalmaxCorner.z));

	// Process each CSV
	for (const QString& csvFileName : foundFiles)
	{
		QString filePath = selectedDir.filePath(csvFileName);
		std::ifstream file(filePath.toStdString());
		if (!file.is_open())
		{
			ccLog::Warning(QString("Could not open %1").arg(filePath));
			continue;
		}

		std::string line;
		while (std::getline(file, line))
		{
			//ccLog::Print(QString("Reading line: %1").arg(QString::fromStdString(line)));

			std::stringstream ss(line);
			std::vector<std::string> cells;
			std::string cell;

			while (std::getline(ss, cell, ';'))
			{
				cells.push_back(QString::fromStdString(cell).trimmed().toStdString());
			}

			if (cells.empty())
				continue;

			QString lastColumn = QString::fromStdString(cells.back()).trimmed();
			QStringList xyzValues = lastColumn.split(",");

			if (xyzValues.size() != 3)
			{
				ccLog::Warning(QString("Invalid XYZ format: %1").arg(lastColumn));
				continue;
			}

			bool xOk = false, yOk = false, zOk = false;
			double x = xyzValues[0].toDouble(&xOk);
			double y = xyzValues[1].toDouble(&yOk);
			double z = xyzValues[2].toDouble(&zOk);

			if (!xOk || !yOk || !zOk)
			{
				ccLog::Warning(QString("Failed to convert to double: %1").arg(lastColumn));
				continue;
			}

			//ccLog::Print(QString("Parsed Point: (%1, %2, %3)").arg(x).arg(y).arg(z));

			// Check if point is within bounding box
			if (x >= globalminCorner.x && x <= globalmaxCorner.x &&
				y >= globalminCorner.y && y <= globalmaxCorner.y &&
				z >= globalminCorner.z && z <= globalmaxCorner.z)
			{
				// Assign a color based on filename
				ccColor::Rgb sphereColor;

				if (csvFileName.contains("AC_Access"))       sphereColor = ccColor::Rgb(255, 255, 0);
				else if (csvFileName.contains("EP_Extra_paved_area"))     sphereColor = ccColor::Rgb(255, 204, 153);
				else if (csvFileName.contains("DS_Downspout"))        sphereColor = ccColor::Rgb(255, 0, 0);
				else if (csvFileName.contains("HP_Horizontal_reflector_point")) sphereColor = ccColor::Rgb(0, 255, 255);
				else if (csvFileName.contains("VS_Vertical_Signs"))
				{
					// Special logic for VS_Vertical_signs
					if (cells.size() > 1 && !QString::fromStdString(cells[2]).trimmed().isEmpty())
						sphereColor = ccColor::Rgb(0, 255, 0);
					else
						sphereColor = ccColor::white;
				}
				else if (csvFileName.contains("IS_Intersections")) sphereColor = ccColor::Rgb(255, 0, 255);
				else if (csvFileName.contains("LG_Traffic_lighting"))       sphereColor = ccColor::Rgb(127, 127, 127);
				else if (csvFileName.contains("LK_Links"))       sphereColor = ccColor::Rgb(255, 187, 252);
				else if (csvFileName.contains("OP_Overpass"))       sphereColor = ccColor::Rgb(255, 0, 127);
				else if (csvFileName.contains("RC_Railway_crossing"))       sphereColor = ccColor::Rgb(153, 153, 0);
				else if (csvFileName.contains("RD_Roundabout"))       sphereColor = ccColor::Rgb(170, 0, 255);
				else if (csvFileName.contains("RP_Road_marking_point"))       sphereColor = ccColor::Rgb(255, 85, 127);
				else if (csvFileName.contains("SS_Sign_support"))       sphereColor = ccColor::Rgb(173, 115, 173);
				else if (csvFileName.contains("TC_Traffic_calming_elements"))       sphereColor = ccColor::Rgb(170, 255, 0);
				else if (csvFileName.contains("TL_Traffic_lights"))       sphereColor = ccColor::Rgb(255, 190, 127);
				else if (csvFileName.contains("VM_Variable_message_panel"))       sphereColor = ccColor::Rgb(150, 220, 255);
				else if (csvFileName.contains("VL_Vertical_reflector"))       sphereColor = ccColor::Rgb(0, 0, 255);
				else if (csvFileName.contains("MS_Milestones"))       sphereColor = ccColor::Rgb(255, 127, 0);

				CCVector3 shiftedCoord(
					static_cast<PointCoordinateType>(x + globalShift.x),
					static_cast<PointCoordinateType>(y + globalShift.y),
					static_cast<PointCoordinateType>(z + globalShift.z)
				);

				tempCloud->addPoint(shiftedCoord);
				tempCloud->addColor(sphereColor);
			}
			else
			{
				ccLog::Print(QString("Point (%1, %2, %3) is outside bounding box").arg(x).arg(y).arg(z));
			}
		}

		file.close();
	}

	if (newtargetWin)
	{
		Temporary_cloud_data = tempCloud;
		newtargetWin->addToOwnDB(tempCloud);
		newtargetWin->redraw();
	}
	else
	{
		ccLog::Warning("newtargetWin is null. Cannot add Temp_Cloud.");
		delete tempCloud;
	}

	//Temporary_cloud_data = tempCloud;
	MainWindow::TheInstance()->addToDB(tempCloud);
	ErrorFinding("FINISH: CREATE SPHERE FROM SAVED CSV");
}

void ccPointPickingGenericInterface::exportPointsInsideBoundingBox(const CCVector3& minCorner, const CCVector3& maxCorner)
{
	ccLog::Print("Starting to export points inside the bounding box...");

	try
	{
		if (!validateSceneDatabase()) return;

		collectLasEntities();

		if (m_toSegment.isEmpty())
		{
			ccLog::Warning("No '.las' entities found in the database.");
			return;
		}

		ccLog::Print(QString("Found %1 '.las' entities for processing.").arg(m_toSegment.size()));

		for (ccHObject* entity : m_toSegment)
		{
			processLasEntity(entity, minCorner, maxCorner);
		}
	}
	catch (const std::exception& e)
	{
		ccLog::Warning(QString("Error in export LAS file: %1").arg(e.what()));
	}

	ccLog::Print("Finished exporting points inside bounding box.");
}

void ccPointPickingGenericInterface::compareSphereWithCSV(const QString& fileName, const QString& X, const QString& Y, const QString& Z)
{
	ErrorFinding("Compare sphere 1");
	ccLog::Print(QString("selected Path %1").arg(selected_Path));
	QString check_file = selected_Path + "/" + fileName;
	ccLog::Print(QString("selected Path %1").arg(check_file));
	QFile file(check_file);

	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open CSV file for reading.");
		return;
	}
	

	ccLog::Print("Comparing the file...");
	QTextStream in(&file);
	int columnCount = 0;

	// Determine the number of columns by reading the first line
	if (!in.atEnd())
	{
		QString firstLine = in.readLine();
		QStringList fields = firstLine.split(";"); // Using ';' as the delimiter
		columnCount = fields.size();
	}
	ErrorFinding("Compare sphere 2");
	// Reset the stream to the beginning of the file
	file.seek(0);
	ErrorFinding("Compare sphere 3");

	auto roundToTwoDecimals = [](double number, int decimalPlaces) -> double {
		double multiplier = std::pow(10, decimalPlaces);  // 10^decimalPlaces
		return std::round(number * multiplier) / multiplier;
		};

	// Read and process the lines
	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";"); // Using ';' as the delimiter

		if (fields.size() >= columnCount)
		{
			ErrorFinding("Compare sphere 4");
			// Get the last column (contains concatenated XYZ values)
			QString lastColumn = fields.last().trimmed();
			QStringList xyzValues = lastColumn.split(","); // Split the concatenated values

			//ccLog::Print(QString("Input Values - X: %1, Y: %2, Z: %3").arg(X).arg(Y).arg(Z));

			if (xyzValues.size() == 3) // Ensure there are exactly three components
			{
				ErrorFinding("Compare sphere 5");

				// Parse and round each value
				double xRounded = roundToTwoDecimals(xyzValues[0].trimmed().toDouble(), 3);
				double yRounded = roundToTwoDecimals(xyzValues[1].trimmed().toDouble(), 3);
				double zRounded = roundToTwoDecimals(xyzValues[2].trimmed().toDouble(), 3);

				// Convert to QString with two decimal places
				QString csvX = QString::number(xRounded, 'f', 2);
				QString csvY = QString::number(yRounded, 'f', 2);
				QString csvZ = QString::number(zRounded, 'f', 2);

				ccLog::Print(QString("CSV Values - X: %1, Y: %2, Z: %3").arg(csvX).arg(csvY).arg(csvZ));
				ccLog::Print(QString("Input Values - X: %1, Y: %2, Z: %3").arg(X).arg(Y).arg(Z));

				
				double inputX = X.toDouble();
				double inputY = Y.toDouble();
				double inputZ = Z.toDouble();

				double tolerance = 0.05; // You can tune this

				if (std::abs(xRounded - inputX) <= tolerance &&
					std::abs(yRounded - inputY) <= tolerance &&
					std::abs(zRounded - inputZ) <= tolerance)
				{
					QString matchedRow = fields.join(";");
					ccLog::Print(QString("Match found in CSV file. Row: %1").arg(matchedRow));
					ErrorFinding("Compare sphere 6");
					ccLog::Print(QString("Match found in CSV file. Row: %1").arg(matchedRow));
					ErrorFinding("Compare sphere 6@@@");
					emit matchFound(fields);
					ErrorFinding("Compare sphere 7");
					file.close();
					break;
				}
			}
		}
	}
	file.close();
}

void ccPointPickingGenericInterface::compareNewSphereWithCSV(const QString& fileName, const QString& X, const QString& Y, const QString& Z, const QString& E, const QString& F, const QString& G, int m_clickedPointIndex)
{
	QString check_file = selected_Path + "/" + fileName;

	QFile file(check_file);
	if (!file.open(QIODevice::ReadWrite | QIODevice::Text))
	{
		ccLog::Error("Failed to open CSV file for reading and writing.");
		return;
	}

	ccLog::Print("Comparing the file...");
	QTextStream in(&file);

	QStringList allLines;
	int columnCount = 0;

	// Read all lines and determine column count from the first valid line
	while (!in.atEnd())
	{
		QString line = in.readLine().trimmed();
		if (!line.isEmpty())
		{
			QStringList fields = line.split(";");
			if (columnCount == 0)
			{
				columnCount = fields.size(); // Set column count based on the first valid line
			}
			allLines.append(line); // Add to the list of all lines
		}
	}

	// Reset the file stream for writing
	file.seek(0);

	bool matchFound = false;

	// Process each line starting from the first line
	for (int i = 0; i < allLines.size(); ++i)
	{
		QString line = allLines[i].trimmed();
		if (line.isEmpty()) continue;

		QStringList fields = line.split(";");

		if (fields.size() >= columnCount)
		{
			// Get the last column and split XYZ values
			QString lastColumn = fields.last().trimmed();
			QStringList xyzValues = lastColumn.split(",");

			if (xyzValues.size() == 3)
			{
				QString csvX = xyzValues[0].trimmed();
				QString csvY = xyzValues[1].trimmed();
				QString csvZ = xyzValues[2].trimmed();

				ccLog::Print(QString("CSV Values - X: %1, Y: %2, Z: %3").arg(csvX).arg(csvY).arg(csvZ));
				ccLog::Print(QString("Input Values - X: %1, Y: %2, Z: %3").arg(X).arg(Y).arg(Z));

				// Compare the values
				if (csvX == X && csvY == Y && csvZ == Z)
				{
					fields[0] = QString::number(m_clickedPointIndex); // Update 0th column
					fields.last() = QString("%1,%2,%3").arg(E).arg(F).arg(G); // Update the last column
					allLines[i] = fields.join(";"); // Reconstruct the line

					ccLog::Print(QString("Match found and updated in CSV file. Row: %1").arg(allLines[i]));
					matchFound = true;
					break;
				}
				else
				{
					ccLog::Print("***X, Y, Z no match found *****");
				}
			}
			else
			{
				ccLog::Print("The last column does not contain three components.");
			}
		}
		else
		{
			ccLog::Print(QString("Invalid row: Field size (%1) is less than column count (%2). Line: %3").arg(fields.size()).arg(columnCount).arg(line));
		}
	}

	// Write back all lines to the file
	QTextStream out(&file);
	for (const QString& line : allLines)
	{
		out << line << "\n";
	}

	file.close();
}

void ccPointPickingGenericInterface::addPointToTempCloud(ccPointCloud* cloud, ccColor::Rgb newColor, double x, double y, double z)
{
	ccLog::Print(QString("Entered addPointToTempCloud with point (%1, %2, %3)").arg(x).arg(y).arg(z));
	ErrorFinding("executing into addPointToTempCloud 1");
	try
	{
		if (!cloud)
		{
			ccLog::Error("Input cloud is null");
			return;
		}
		ErrorFinding("executing into addPointToTempCloud 2");
		ccPointCloud* newCloud = new ccPointCloud();
		newCloud->setGlobalShift(scale); // Assumes 'scale' is defined elsewhere
		ErrorFinding("executing into addPointToTempCloud 3");
		newCloud->reserve(cloud->size() + 1);
		ErrorFinding("executing into addPointToTempCloud 4");
		if (cloud->hasColors())
		{
			newCloud->reserveTheRGBTable();
			newCloud->showColors(true);
		}
		ErrorFinding("executing into addPointToTempCloud 5");
		if (cloud->hasNormals())
		{
			newCloud->reserveTheNormsTable();
			newCloud->showNormals(true);
		}
		ErrorFinding("executing into addPointToTempCloud 6");
		// Clone scalar fields
		std::vector<CCCoreLib::ScalarField*> newScalarFields;
		for (unsigned j = 0; j < cloud->getNumberOfScalarFields(); ++j)
		{
			CCCoreLib::ScalarField* origSF = cloud->getScalarField(j);
			if (origSF)
			{
				int sfIdx = newCloud->addScalarField(origSF->getName());
				if (sfIdx >= 0)
					newScalarFields.push_back(newCloud->getScalarField(sfIdx));
				else
					newScalarFields.push_back(nullptr);
			}
			else
			{
				newScalarFields.push_back(nullptr);
			}
		}
		ErrorFinding("executing into addPointToTempCloud 7");
		// Copy all existing points
		for (unsigned i = 0; i < cloud->size(); ++i)
		{
			newCloud->addPoint(*cloud->getPoint(i));

			if (cloud->hasColors())
			{
				const ccColor::Rgb& color = cloud->getPointColor(i);
				newCloud->addColor(color);
			}

			if (cloud->hasNormals())
			{
				const CCVector3& normal = cloud->getPointNormal(i);
				newCloud->addNorm(normal);
			}

			for (unsigned j = 0; j < newScalarFields.size(); ++j)
			{
				if (newScalarFields[j])
				{
					CCCoreLib::ScalarField* origSF = cloud->getScalarField(j);
					newScalarFields[j]->addElement(origSF->getValue(i));
				}
			}
		}
		ErrorFinding("executing into addPointToTempCloud 8");
		// Add the new point
		newCloud->addPoint(CCVector3(static_cast<PointCoordinateType>(x),
			static_cast<PointCoordinateType>(y),
			static_cast<PointCoordinateType>(z)));
		ErrorFinding("executing into addPointToTempCloud 9");
		if (cloud->hasColors())
		{
			newCloud->addColor(newColor); // Red color for new point
		}
		ErrorFinding("executing into addPointToTempCloud 10");
		if (cloud->hasNormals())
		{
			newCloud->addNorm(CCVector3(0, 0, 1)); // Default normal
		}
		ErrorFinding("executing into addPointToTempCloud 11");
		for (auto& sf : newScalarFields)
		{
			if (sf)
				sf->addElement(0); // Default scalar value
		}
		ErrorFinding("executing into addPointToTempCloud 12");
		newCloud->setName(cloud->getName());
		newCloud->resize(newCloud->size());
		ErrorFinding("executing into addPointToTempCloud 13");
		if (cloud->getNumberOfScalarFields() > 0)
		{
			int sfIdx = cloud->getCurrentDisplayedScalarFieldIndex();
			if (sfIdx >= 0 && sfIdx < static_cast<int>(newScalarFields.size()) && newScalarFields[sfIdx])
			{
				newCloud->setCurrentScalarField(sfIdx);
				newCloud->showSF(true);
			}
		}
		ErrorFinding("executing into addPointToTempCloud 14");
		newCloud->setPointSize(16);
		ErrorFinding("executing into addPointToTempCloud 15");
		// Remove old cloud from DB and window
		if (newtargetWin)
		{
			ErrorFinding("executing into addPointToTempCloud 16");
			newtargetWin->removeFromOwnDB(cloud);
			ErrorFinding("executing into addPointToTempCloud 17");
		}
		else
		{
			ccLog::Warning("newtargetWin is null - skipping removeFromOwnDB");
		}
		ErrorFinding("executing into addPointToTempCloud 18");
		MainWindow::TheInstance()->removeFromDB(cloud);
		ErrorFinding("executing into addPointToTempCloud 19");
		// Add new cloud to DB and display
		MainWindow::TheInstance()->addToDB(newCloud);
		Temporary_cloud_data = newCloud;
		ErrorFinding("executing into addPointToTempCloud 20");
		if (newtargetWin)
		{
			newtargetWin->addToOwnDB(newCloud);
			newtargetWin->redraw();
		}
		else
		{
			ccLog::Warning("newtargetWin is null - cannot add or redraw new cloud");
		}
	}
	catch (const std::exception& e)
	{
		ccLog::Error(QString("Standard exception caught in addPointToTempCloud: %1").arg(e.what()));
	}
	catch (...)
	{
		ccLog::Error("Unknown exception caught in addPointToTempCloud.");
	}
}

void ccPointPickingGenericInterface::addPointToOriginalCloud(ccPointCloud* cloud, ccColor::Rgb newColor, double x, double y, double z)
{
	ccLog::Print(QString("Entered into original cloud %1, size %2").arg(cloud->getName()).arg(cloud->size()));
	ErrorFinding("executing into # addPointToOriginalCloud 1");
	try
	{
		if (!cloud)
		{
			ccLog::Error("Input cloud is null");
			return;
		}
		ErrorFinding("executing into # addPointToOriginalCloud 2");
		newCloud = new ccPointCloud();
		newCloud->setGlobalShift(scale); // Assumes 'scale' is defined elsewhere
		ErrorFinding("executing into # addPointToOriginalCloud 3");
		ErrorFinding(QString(cloud->size()));
		newCloud->reserve(cloud->size() + 1);
		ErrorFinding("executing into # addPointToOriginalCloud 4");
		if (cloud->hasColors())
		{
			newCloud->reserveTheRGBTable();
			newCloud->showColors(true);
		}
		ErrorFinding("executing into # addPointToOriginalCloud 5");
		if (cloud->hasNormals())
		{
			newCloud->reserveTheNormsTable();
			newCloud->showNormals(true);
		}
		ErrorFinding("executing into # addPointToOriginalCloud 6");
		// Clone scalar fields
		std::vector<CCCoreLib::ScalarField*> newScalarFields;
		for (unsigned j = 0; j < cloud->getNumberOfScalarFields(); ++j)
		{
			CCCoreLib::ScalarField* origSF = cloud->getScalarField(j);
			if (origSF)
			{
				int sfIdx = newCloud->addScalarField(origSF->getName());
				if (sfIdx >= 0)
					newScalarFields.push_back(newCloud->getScalarField(sfIdx));
				else
					newScalarFields.push_back(nullptr);
			}
			else
			{
				newScalarFields.push_back(nullptr);
			}
		}
		ErrorFinding("executing into # addPointToOriginalCloud 7");
		// Copy all existing points
		for (unsigned i = 0; i < cloud->size(); ++i)
		{
			newCloud->addPoint(*cloud->getPoint(i));

			if (cloud->hasColors())
			{
				const ccColor::Rgb& color = cloud->getPointColor(i);
				newCloud->addColor(color);
			}

			if (cloud->hasNormals())
			{
				const CCVector3& normal = cloud->getPointNormal(i);
				newCloud->addNorm(normal);
			}

			for (unsigned j = 0; j < newScalarFields.size(); ++j)
			{
				if (newScalarFields[j])
				{
					CCCoreLib::ScalarField* origSF = cloud->getScalarField(j);
					newScalarFields[j]->addElement(origSF->getValue(i));
				}
			}
		}
		ErrorFinding("executing into # addPointToOriginalCloud 8");
		// Add the new point
		newCloud->addPoint(CCVector3(static_cast<PointCoordinateType>(x),
			static_cast<PointCoordinateType>(y),
			static_cast<PointCoordinateType>(z)));
		ErrorFinding("executing into # addPointToOriginalCloud 9");
		if (cloud->hasColors())
		{
			newCloud->addColor(newColor); // Red color for new point
		}
		ErrorFinding("executing into # addPointToOriginalCloud 10");
		if (cloud->hasNormals())
		{
			newCloud->addNorm(CCVector3(0, 0, 1)); // Default normal
		}
		ErrorFinding("executing into # addPointToOriginalCloud 11");
		for (auto& sf : newScalarFields)
		{
			if (sf)
				sf->addElement(0); // Default scalar value
		}
		ErrorFinding("executing into # addPointToOriginalCloud 12");
		newCloud->setName(cloud->getName());
		newCloud->resize(newCloud->size());
		ErrorFinding("executing into # addPointToOriginalCloud 13");
		if (cloud->getNumberOfScalarFields() > 0)
		{
			int sfIdx = cloud->getCurrentDisplayedScalarFieldIndex();
			if (sfIdx >= 0 && sfIdx < static_cast<int>(newScalarFields.size()) && newScalarFields[sfIdx])
			{
				newCloud->setCurrentScalarField(sfIdx);
				newCloud->showSF(true);
			}
		}
		ErrorFinding("executing into # addPointToOriginalCloud 14");
		newCloud->setPointSize(16);
		ErrorFinding("executing into # addPointToOriginalCloud 15");
		// Remove old cloud from DB and window
		if (m_associatedWin)
		{
			ErrorFinding("executing into # addPointToOriginalCloud 16");
			m_associatedWin->removeFromOwnDB(cloud);
			ErrorFinding("executing into # addPointToOriginalCloud 17");
		}
		else
		{
			ccLog::Warning("newtargetWin is null - skipping removeFromOwnDB");
		}

		MainWindow::TheInstance()->removeFromDB(cloud);
		ErrorFinding("executing into # addPointToOriginalCloud 18");
		// Add new cloud to DB and display
		MainWindow::TheInstance()->addToDB(newCloud);
		Original_cloud_data = newCloud;
		Reference_Original_cloud_data = newCloud;
		ccLog::Print(QString("[after] cloud is present: %1, size %2").arg(Original_cloud_data->getName()).arg(Original_cloud_data->size()));

		ErrorFinding("executing into # addPointToOriginalCloud 19");
		if (m_associatedWin)
		{
			m_associatedWin->addToOwnDB(newCloud);
			m_associatedWin->redraw();
			ErrorFinding("executing into # addPointToOriginalCloud 20");
		}
		else
		{
			ccLog::Warning("newtargetWin is null - cannot add or redraw new cloud");
		}

		ccLog::Print("@@@@@@ completed @@@@@@");

		original = true;
		Original_Data_Cloud1 = true;
	}
	catch (const std::exception& e)
	{
		ccLog::Error(QString("Standard exception caught in addPointToTempCloud: %1").arg(e.what()));
	}
	catch (...)
	{
		ccLog::Error("Unknown exception caught in addPointToTempCloud.");
	}
}

void ccPointPickingGenericInterface::compareSphereWithCSVAndUpdateZ_Value(const QString& fileName, const QString& X, const QString& Y, const QString& Z, const QString& Updated_Z_Value)
{
	ErrorFinding("Compare sphere 1");

	QString check_file = selected_Path + "/" + fileName;

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open CSV file for reading.");
		return;
	}

	ccLog::Print("Comparing the file...");
	QTextStream in(&file);
	QStringList lines;
	int columnCount = 0;

	// Read all lines into memory
	while (!in.atEnd())
	{
		lines << in.readLine();
	}
	file.close();

	// Determine number of columns from the first line
	if (!lines.isEmpty())
	{
		QStringList fields = lines[0].split(";");
		columnCount = fields.size();
	}

	auto roundToDecimals = [](double number, int decimals) -> double {
		double factor = std::pow(10.0, decimals);
		return std::round(number * factor) / factor;
		};

	bool matchFound = false;

	// Input double values
	double inputX = X.toDouble();
	double inputY = Y.toDouble();
	double inputZ = Z.toDouble();
	double tolerance = 0.05;

	for (int i = 0; i < lines.size(); ++i)
	{
		QStringList fields = lines[i].split(";");
		if (fields.size() >= columnCount)
		{
			QStringList xyzValues = fields.last().trimmed().split(",");

			if (xyzValues.size() >= 2) // Accept missing Z
			{
				bool xOk, yOk;
				double xVal = xyzValues[0].trimmed().toDouble(&xOk);
				double yVal = xyzValues[1].trimmed().toDouble(&yOk);
				double zVal = (xyzValues.size() >= 3) ? xyzValues[2].trimmed().toDouble() : 0.0;

				if (!xOk || !yOk)
					continue;

				double xRounded = roundToDecimals(xVal, 3);
				double yRounded = roundToDecimals(yVal, 3);
				double zRounded = roundToDecimals(zVal, 3);

				if (std::abs(xRounded - inputX) <= tolerance &&
					std::abs(yRounded - inputY) <= tolerance &&
					std::abs(zRounded - inputZ) <= tolerance)
				{
					ErrorFinding("Compare sphere 6");

					A = xRounded + scaleX;
					B = yRounded + scaleY;
					C = Updated_Z_Value.toDouble() + scaleZ;

					// Construct updated XYZ with new Z
					QString updatedXYZ = QString("%1,%2,%3")
						.arg(QString::number(xRounded, 'f', 3))
						.arg(QString::number(yRounded, 'f', 3))
						.arg(Updated_Z_Value);

					// Replace last column
					fields[columnCount - 1] = updatedXYZ;
					lines[i] = fields.join(";");

					ccLog::Print(QString("Match found and updated. New row: %1").arg(lines[i]));
					ccLog::Print(QString("A : %1, B : %2, C : %3")
						.arg(QString::number(A, 'f', 6))
						.arg(QString::number(B, 'f', 6))
						.arg(QString::number(C, 'f', 6)));

					matchFound = true;
					break;
				}
			}
		}
	}

	// If match was found, write the updated lines back to the file
	if (matchFound)
	{
		if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
		{
			ccLog::Error("Failed to open CSV file for writing.");
			return;
		}
		QTextStream out(&file);
		for (const QString& line : lines)
			out << line << "\n";
		file.close();
		ccLog::Print("CSV file successfully updated.");
	}
	else
	{
		ccLog::Print("No matching row found to update.");
	}
}

void ccPointPickingGenericInterface::ErrorFinding(const QString& message)
{
	QString filePath = "C:/Required/ErrorLog.txt";

	// Open the file in append mode
	QFile file(filePath);
	if (file.open(QIODevice::Append | QIODevice::Text))
	{
		QTextStream out(&file);

		// Get the current timestamp
		QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");

		// Write the timestamp and the message to the file
		out << timestamp << " - " << message << "\n";

		// Close the file
		file.close();
	}
	else
	{
		// Log to the console if file can't be opened
		qWarning() << "Unable to open log file:" << filePath;
	}
}

int ccPointPickingGenericInterface::countRowsInCSV(const QString& filename, Ui::Assert_Count* Assert_Count, bool bLighting, bool bTrafficSign, bool bVerticalSign) const
{
	// Check if the filename is empty
	if (filename.isEmpty()) {
		ccLog::Error("Filename is empty. Cannot count rows in CSV.");
		return 0;
	}

	QString check_file = selected_Path + "/" + filename;
	/*QString check_file =  filename;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		ccLog::Error("Failed to open file: " + filename);
		return 0; // Return 0 if the file can't be opened
	}

	int rowCount = 0;
	QTextStream in(&file);

	// Log file reading start
	ccLog::Print("Starting to count rows in CSV file: " + filename);

	while (!in.atEnd()) {
		QString line = in.readLine();
		if (!line.trimmed().isEmpty()) {
			rowCount++;
		}
		else {
			ccLog::Print("Skipping empty line.");
		}
	}

	file.close();
	ccLog::Print(QString("Completed row count. Total non-empty rows: %1").arg(rowCount));

	// Update the UI fields based on the conditions
	if (Assert_Count) {
		if (bAccess) {
			Assert_Count->lineEdit_2->setText(QString::number(rowCount));
		}
		else if (bExtra_paved_area) {
			Assert_Count->lineEdit->setText(QString::number(rowCount));
		}
		else if (bDownspout) {
			Assert_Count->lineEdit_4->setText(QString::number(rowCount));
		}
		else if (bVertical_Signs) {
			Assert_Count->lineEdit_5->setText(QString::number(rowCount));
		}
		else if (bIntersections) {
			Assert_Count->lineEdit_6->setText(QString::number(rowCount));
		}
		else if (bLighting) {
			Assert_Count->lineEdit_7->setText(QString::number(rowCount));
		}
		else if (bLinks) {
			Assert_Count->lineEdit_3->setText(QString::number(rowCount));
		}
		else if (bVertical_reflector) {
			Assert_Count->lineEdit_13->setText(QString::number(rowCount));
		}
		else if (bMilestones) {
			Assert_Count->lineEdit_9->setText(QString::number(rowCount));
		}
		else if (bOverpass) {
			Assert_Count->lineEdit_12->setText(QString::number(rowCount));
		}
		else if (bRailway_crossing) {
			Assert_Count->lineEdit_10->setText(QString::number(rowCount));
		}
		else if (bRoundabout) {
			Assert_Count->lineEdit_15->setText(QString::number(rowCount));
		}
		else if (bRoad_marking_point) {
			Assert_Count->lineEdit_14->setText(QString::number(rowCount));
		}
		else if (bSign_support) {
			Assert_Count->lineEdit_16->setText(QString::number(rowCount));
		}
		else if (bTraffic_calming_elements) {
			Assert_Count->lineEdit_18->setText(QString::number(rowCount));
		}
		else if (bTraffic_lights) {
			Assert_Count->lineEdit_17->setText(QString::number(rowCount));
		}
		else if (bVariable_message_panel) {
			Assert_Count->lineEdit_11->setText(QString::number(rowCount));
		}
		else if (bHorizontal_reflector_point) {
			Assert_Count->lineEdit_8->setText(QString::number(rowCount));
		}
	}
	/*else {
		ccLog::Error("Assert_Count UI is not initialized.");
	}*/

	return rowCount;
}

void ccPointPickingGenericInterface::Distance()
{
	if (m_pickedPoints.size() < 2)
	{
		ccLog::Warning("Please pick two points to calculate the distance.");
		return;
	}

	ErrorFinding("Finding the distance between the given two points $ 1");
	// Retrieve the first two picked points
	const CCVector3& point1 = m_pickedPoints[0];
	const CCVector3& point2 = m_pickedPoints[1];

	ErrorFinding("Finding the distance between the given two points $ 2");
	createPolyline(point1, point2);
	ErrorFinding("Finding the distance between the given two points $ 3");

	// Calculate Euclidean distance
	distance = std::sqrt(
		std::pow(point2.x - point1.x, 2) +
		std::pow(point2.y - point1.y, 2) +
		std::pow(point2.z - point1.z, 2)
	);

	ErrorFinding("Finding the distance between the given two points $ 4");
	if (dis1)
	{
		distance1 = distance;
	}
	else if (dis2)
	{
		distance2 = distance;
	}
	else if (dis3)
	{
		distance3 = distance;
	}
	else if (dis4)
	{
		distance4 = distance;
	}

	ErrorFinding("Finding the distance between the given two points $ 5");
	// Output the result
	ccLog::Print(QString("Distance between points: %1").arg(distance3));
}

void ccPointPickingGenericInterface::openMatchDialogAC_Access(const QStringList& matchedFields)
{
	m_active_bool = "bAccess";

	QDialog AC_Access;
	Ui::AC_Access AC_AccessUi{};
	AC_AccessUi.setupUi(&AC_Access);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"AC_Type",AC_AccessUi.comboBox},
	{"AC_Margin",AC_AccessUi.comboBox_2},
	};

	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{
				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());
			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}

	AC_AccessUi.lineEdit_2->setText(matchedFields.at(0));
	AC_AccessUi.lineEdit->setText(matchedFields.at(1));
	AC_AccessUi.comboBox->setCurrentText(matchedFields.at(2));
	AC_AccessUi.comboBox_2->setCurrentText(matchedFields.at(3));
	AC_AccessUi.lineEdit_3->setText(matchedFields.at(4));
	AC_AccessUi.lineEdit_4->setText(matchedFields.at(5));

	QString coordStr = matchedFields.at(5); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	AC_AccessUi.okbutton->setText("Update");
	AC_AccessUi.cancelButton->setText("Delete");

	QObject::connect(AC_AccessUi.okbutton, &QPushButton::clicked, [=, &AC_Access]()
	{
		//Original_Data_Cloud1 = true;
		updateCSVFromDialogAC_Access("AC_Access.csv", AC_AccessUi, matchedFields);
		
		AC_Access.accept();
	});

	QObject::connect(AC_AccessUi.cancelButton, &QPushButton::clicked, [=, &AC_Access]()
	{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud 222222 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");
			
			//ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			//if (originalCloudCast && originalCloudCast->size() >= 0)
			//{
			//	ErrorFinding("found the original cloud while ** through open match dialog");
			//	QString cloudName = Original_cloud_data->getName();
			//	//ccLog::Print(QString("[DEBUG] Original cloud is present: %1").arg(cloudName));
			//	ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
			//	removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			//}
			//else
			//{
			//	ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			//}
			deleteMatchingRowFromCSV("AC_Access.csv", matchedFields);
			AC_Access.reject();

	});

	QObject::connect(AC_AccessUi.CopyButton, &QPushButton::clicked, [=, &AC_Access]()
		{
			m_copiedValues_1.clear();
			m_copiedValues_1 << AC_AccessUi.lineEdit->text();
			m_copiedValues_1 << AC_AccessUi.comboBox->currentText();
			m_copiedValues_1 << AC_AccessUi.comboBox_2->currentText();
			m_copiedValues_1 << AC_AccessUi.lineEdit_3->text();

			QString copiedText = m_copiedValues_1.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(AC_AccessUi.PasteButton, &QPushButton::clicked, [=, &AC_Access]()
		{
			QLineEdit* lineEdit = AC_AccessUi.lineEdit;
			QLineEdit* lineEdit3 = AC_AccessUi.lineEdit_3;

			QComboBox* comboBox = AC_AccessUi.comboBox;
			QComboBox* comboBox2 = AC_AccessUi.comboBox_2;

			if (m_copiedValues_1.size() < 4) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_1[0]); // lineEdit_2
			comboBox->setCurrentText(m_copiedValues_1[1]); // comboBox
			comboBox2->setCurrentText(m_copiedValues_1[2]); // comboBox_2
			lineEdit3->setText(m_copiedValues_1[3]); // lineEdit_3

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_1.join(","));

		});

	AC_Access.exec();

}

void ccPointPickingGenericInterface::openMatchDialogEP_Extra_paved_area(const QStringList& matchedFields)
{
	m_active_bool = "bExtra_paved_area";

	QDialog EP_Extra_paved_area;
	Ui::EP_Extra_paved_area EP_Extra_paved_areaUi{};
	EP_Extra_paved_areaUi.setupUi(&EP_Extra_paved_area);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	auto sanitizeText = [](const QString& text) -> QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QMap<QString, QComboBox*> comboBoxMap = {
		{"EP_Description",EP_Extra_paved_areaUi.comboBox},
		{"EP_Margin",EP_Extra_paved_areaUi.comboBox_2}

	};

	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{

				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());

			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}

	EP_Extra_paved_areaUi.lineEdit_2->setText(matchedFields.at(0));
	EP_Extra_paved_areaUi.lineEdit->setText(matchedFields.at(1));
	EP_Extra_paved_areaUi.comboBox->setCurrentText(matchedFields.at(2));
	EP_Extra_paved_areaUi.comboBox_2->setCurrentText(matchedFields.at(3));
	EP_Extra_paved_areaUi.lineEdit_3->setText(matchedFields.at(4));
	EP_Extra_paved_areaUi.lineEdit_5->setText(matchedFields.at(5));

	QString coordStr = matchedFields.at(5); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	EP_Extra_paved_areaUi.okbutton->setText("Update");
	EP_Extra_paved_areaUi.cancelButton->setText("Delete");

	QObject::connect(EP_Extra_paved_areaUi.okbutton, &QPushButton::clicked, [=, &EP_Extra_paved_area]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogEP_Extra_paved_area("EP_Extra_paved_area.csv", EP_Extra_paved_areaUi, matchedFields);
			
			EP_Extra_paved_area.accept();
		});

	QObject::connect(EP_Extra_paved_areaUi.cancelButton, &QPushButton::clicked, [=, &EP_Extra_paved_area]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud 11111111 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");
			//ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			//if (originalCloudCast && originalCloudCast->size() >= 0)
			//{
			//	ErrorFinding("found the original cloud while ** through open match dialog");
			//	QString cloudName = Original_cloud_data->getName();
			//	//ccLog::Print(QString("[DEBUG] Original cloud is present: %1").arg(cloudName));
			//	ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
			//	removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			//}
			//else
			//{
			//	ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			//}
			deleteMatchingRowFromCSV("EP_Extra_paved_area.csv", matchedFields);
			EP_Extra_paved_area.reject();
		});
	QObject::connect(EP_Extra_paved_areaUi.CopyButton, &QPushButton::clicked, [=, &EP_Extra_paved_area]()
		{
			m_copiedValues_2.clear();

			m_copiedValues_2 << EP_Extra_paved_areaUi.lineEdit->text();
			m_copiedValues_2 << EP_Extra_paved_areaUi.comboBox->currentText();
			m_copiedValues_2 << EP_Extra_paved_areaUi.comboBox_2->currentText();
			m_copiedValues_2 << EP_Extra_paved_areaUi.lineEdit_3->text();

			QString copiedText = m_copiedValues_2.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(EP_Extra_paved_areaUi.PasteButton, &QPushButton::clicked, [=, &EP_Extra_paved_area]()
		{
			QLineEdit* lineEdit = EP_Extra_paved_areaUi.lineEdit;
			QLineEdit* lineEdit3 = EP_Extra_paved_areaUi.lineEdit_3;

			QComboBox* comboBox = EP_Extra_paved_areaUi.comboBox;
			QComboBox* comboBox2 = EP_Extra_paved_areaUi.comboBox_2;

			if (m_copiedValues_2.size() < 4) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_2[0]); // lineEdit_2
			comboBox->setCurrentText(m_copiedValues_2[1]); // comboBox
			comboBox2->setCurrentText(m_copiedValues_2[2]); // comboBox_2
			lineEdit3->setText(m_copiedValues_2[3]); // lineEdit_3

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_2.join(","));

		});

	EP_Extra_paved_area.exec();
}

void ccPointPickingGenericInterface::openMatchDialogDS_Downspout(const QStringList& matchedFields)
{
	m_active_bool = "bDownspout";

	QDialog DS_Downspout;
	Ui::DS_Downspout DS_DownspoutUi{};
	DS_DownspoutUi.setupUi(&DS_Downspout);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"DS_Margin",DS_DownspoutUi.comboBox}
	};
	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{

				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());

			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}
	DS_DownspoutUi.lineEdit_2->setText(matchedFields.at(0));
	DS_DownspoutUi.lineEdit->setText(matchedFields.at(1));
	DS_DownspoutUi.comboBox->setCurrentText(matchedFields.at(2));
	DS_DownspoutUi.lineEdit_3->setText(matchedFields.at(3));
	DS_DownspoutUi.lineEdit_4->setText(matchedFields.at(4));

	QString coordStr = matchedFields.at(4); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	DS_DownspoutUi.okbutton->setText("Update");
	DS_DownspoutUi.cancelButton->setText("Delete");

	QObject::connect(DS_DownspoutUi.okbutton, &QPushButton::clicked, [=, &DS_Downspout]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogDS_Downspout("DS_Downspout.csv", DS_DownspoutUi, matchedFields);

			DS_Downspout.accept();
		});
	QObject::connect(DS_DownspoutUi.cancelButton, &QPushButton::clicked, [=, &DS_Downspout]()
	{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud 11111111 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);

			//ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			//if (originalCloudCast && originalCloudCast->size() >= 0)
			//{
			//	ErrorFinding("found the original cloud while ** through open match dialog");
			//	QString cloudName = Original_cloud_data->getName();
			//	//ccLog::Print(QString("[DEBUG] Original cloud is present: %1").arg(cloudName));
			//	ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
			//	removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			//}
			//else
			//{
			//	ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			//}
			deleteMatchingRowFromCSV("DS_Downspout.csv", matchedFields);
			DS_Downspout.reject();
	});

	QObject::connect(DS_DownspoutUi.CopyButton, &QPushButton::clicked, [=, &DS_Downspout]()
		{
			m_copiedValues_3.clear();

			m_copiedValues_3 << DS_DownspoutUi.lineEdit->text();
			m_copiedValues_3 << DS_DownspoutUi.comboBox->currentText();
			m_copiedValues_3 << DS_DownspoutUi.lineEdit_3->text();

			QString copiedText = m_copiedValues_3.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(DS_DownspoutUi.PasteButton, &QPushButton::clicked, [=, &DS_Downspout]()
		{
			QLineEdit* lineEdit = DS_DownspoutUi.lineEdit;
			QLineEdit* lineEdit3 = DS_DownspoutUi.lineEdit_3;

			QComboBox* comboBox = DS_DownspoutUi.comboBox;


			if (m_copiedValues_3.size() < 3) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_3[0]); // lineEdit_2
			comboBox->setCurrentText(m_copiedValues_3[1]); // comboBox
			lineEdit3->setText(m_copiedValues_3[2]); // lineEdit_3

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_3.join(","));

		});

	DS_Downspout.exec();

}

void ccPointPickingGenericInterface::openMatchDialogHP_Horizontal_reflector_point(const QStringList& matchedFields)
{
	m_active_bool = "bHorizontal_reflector_point";

	QDialog HP_Horizontal_reflector_point;
	Ui::HP_Horizontal_reflector_point HP_Horizontal_reflector_pointUi{};
	HP_Horizontal_reflector_pointUi.setupUi(&HP_Horizontal_reflector_point);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"HP_Margin",HP_Horizontal_reflector_pointUi.comboBox},
	{"HP_Type",HP_Horizontal_reflector_pointUi.comboBox_2}
	};

	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{

				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());

			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}

	HP_Horizontal_reflector_pointUi.lineEdit_2->setText(matchedFields.at(0));
	HP_Horizontal_reflector_pointUi.lineEdit->setText(matchedFields.at(1));
	HP_Horizontal_reflector_pointUi.comboBox->setCurrentText(matchedFields.at(2));
	HP_Horizontal_reflector_pointUi.comboBox_2->setCurrentText(matchedFields.at(3));
	HP_Horizontal_reflector_pointUi.lineEdit_3->setText(matchedFields.at(4));
	HP_Horizontal_reflector_pointUi.lineEdit_4->setText(matchedFields.at(5));

	QString coordStr = matchedFields.at(5); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	HP_Horizontal_reflector_pointUi.okbutton->setText("Update");
	HP_Horizontal_reflector_pointUi.cancelButton->setText("Delete");

	QObject::connect(HP_Horizontal_reflector_pointUi.okbutton, &QPushButton::clicked, [=, &HP_Horizontal_reflector_point]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogHP_Horizontal_reflector_point("HP_Horizontal_reflector_point.csv", HP_Horizontal_reflector_pointUi, matchedFields);

			HP_Horizontal_reflector_point.accept();
		});

	QObject::connect(HP_Horizontal_reflector_pointUi.cancelButton, &QPushButton::clicked, [=, &HP_Horizontal_reflector_point]()
	{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
			ErrorFinding("Performing the removePointFromOriginalCloud 3333333 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");
			/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			if (originalCloudCast && originalCloudCast->size() >= 0)
			{
				ErrorFinding("founf the original cloud while ** through open match dialog");
				QString cloudName = Original_cloud_data->getName();
				ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
				removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			}
			else
			{
				ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			}*/


			deleteMatchingRowFromCSV("HP_Horizontal_reflector_point.csv", matchedFields);
			HP_Horizontal_reflector_point.reject();
	});

	QObject::connect(HP_Horizontal_reflector_pointUi.CopyButton, &QPushButton::clicked, [=, &HP_Horizontal_reflector_point]()
		{
			m_copiedValues_4.clear();

			m_copiedValues_4 << HP_Horizontal_reflector_pointUi.lineEdit->text();
			m_copiedValues_4 << HP_Horizontal_reflector_pointUi.comboBox->currentText();
			m_copiedValues_4 << HP_Horizontal_reflector_pointUi.comboBox_2->currentText();
			m_copiedValues_4 << HP_Horizontal_reflector_pointUi.lineEdit_3->text();

			QString copiedText = m_copiedValues_4.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(HP_Horizontal_reflector_pointUi.PasteButton, &QPushButton::clicked, [=, &HP_Horizontal_reflector_point]()
		{
			QLineEdit* lineEdit = HP_Horizontal_reflector_pointUi.lineEdit;
			QLineEdit* lineEdit3 = HP_Horizontal_reflector_pointUi.lineEdit_3;

			QComboBox* comboBox = HP_Horizontal_reflector_pointUi.comboBox;
			QComboBox* comboBox2 = HP_Horizontal_reflector_pointUi.comboBox_2;

			if (m_copiedValues_4.size() < 4) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			comboBox->setCurrentText(m_copiedValues_4[1]); // comboBox
			comboBox2->setCurrentText(m_copiedValues_4[2]); // comboBox_2
			lineEdit3->setText(m_copiedValues_4[3]); // lineEdit_3

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_4.join(","));

		});

	HP_Horizontal_reflector_point.exec();
}

void ccPointPickingGenericInterface::openMatchDialogVS_Vertical_Signs(const QStringList& matchedFields)
{
	m_active_bool = "bVertical_Signs";

	QDialog VS_Vertical_Signs;
	Ui::VS_Vertical_Signs VS_Vertical_SignsUi{};
	VS_Vertical_SignsUi.setupUi(&VS_Vertical_Signs);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"VS_Margin",VS_Vertical_SignsUi.comboBox_2},
	{"VS_Sense",VS_Vertical_SignsUi.comboBox_3},
	{"VS_Post_Type",VS_Vertical_SignsUi.comboBox_4},
	{"VS_Message_Type",VS_Vertical_SignsUi.comboBox_5},
	};

	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{
				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());
			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}
	VS_Vertical_SignsUi.lineEdit_2->setText(matchedFields.at(0));
	VS_Vertical_SignsUi.lineEdit->setText(matchedFields.at(1));
	VS_Vertical_SignsUi.lineEdit_7->setText(matchedFields.at(2));
	VS_Vertical_SignsUi.comboBox_2->setCurrentText(matchedFields.at(3));
	VS_Vertical_SignsUi.comboBox_3->setCurrentText(matchedFields.at(4));
	VS_Vertical_SignsUi.comboBox_4->setCurrentText(matchedFields.at(5));
	VS_Vertical_SignsUi.comboBox_5->setCurrentText(matchedFields.at(6));
	VS_Vertical_SignsUi.lineEdit_3->setText(matchedFields.at(7));
	//VS_Vertical_SignsUi.lineEdit_4->setText(matchedFields.at(8));

	if (distance1 > 0.0)
	{
		VS_Vertical_SignsUi.lineEdit_4->setText(QString::number(distance1, 'f', 1));
		//distance1 = 0.0;
	}
	else
	{
		//ccLog::Print("distance is not found");
		VS_Vertical_SignsUi.lineEdit_4->setText(matchedFields.at(8));
	}


	VS_Vertical_SignsUi.lineEdit_5->setText(matchedFields.at(9));
	VS_Vertical_SignsUi.lineEdit_6->setText(matchedFields.at(10));

	QString coordStr = matchedFields.at(10); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	VS_Vertical_SignsUi.okbutton->setText("Update");
	VS_Vertical_SignsUi.cancelButton->setText("Delete");

	QObject::connect(VS_Vertical_SignsUi.height1, &QToolButton::clicked, [=, &VS_Vertical_Signs]()
		{
			if (Stored_polyline)
			{
				newtargetWin->removeFromOwnDB(Stored_polyline);
				delete Stored_polyline;
				Stored_polyline = nullptr;
			}

			// Retrieve the value from lineEdit_13
			QString lastColumnValue = VS_Vertical_SignsUi.lineEdit_6->text();

			auto roundToTwoDecimals = [](double number, int decimalPlaces) -> double {
				double multiplier = std::pow(10, decimalPlaces);  // 10^decimalPlaces
				return std::round(number * multiplier) / multiplier;
				};

			// Split the value into X, Y, and Z
			QStringList coordinates = lastColumnValue.split(',');
			if (coordinates.size() == 3) // Ensure the value has exactly three components
			{
				double xRounded = roundToTwoDecimals(coordinates[0].trimmed().toDouble(), 3);
				double yRounded = roundToTwoDecimals(coordinates[1].trimmed().toDouble(), 3);
				double zRounded = roundToTwoDecimals(coordinates[2].trimmed().toDouble(), 3);

				LastX = QString::number(xRounded, 'f', 2);
				LastY = QString::number(yRounded, 'f', 2);
				LastZ = QString::number(zRounded, 'f', 2);

				ccLog::Print(QString("Extracted Coordinates: LastX = %1, LastY = %2, LastZ = %3")
					.arg(LastX)
					.arg(LastY)
					.arg(LastZ));

			}
			else
			{
				ccLog::Error("lineEdit_13 value does not contain valid X, Y, Z coordinates.");
			}
			Original_Data_Cloud1 = true;
			updateCSVFromDialogVS_Vertical_Signs("VS_Vertical_Signs.csv", VS_Vertical_SignsUi, matchedFields);
			VS_Vertical_Signs.accept();
			countRowsInCSV("VS_Vertical_Signs.csv", Assert_Count, false, false, false);

			addNew = true;
			dis1 = true;
			dis2 = false;
			dis3 = false;
			dis4 = false;
			bVertical_Signs = false;
			reference_point = false;

		});

	QObject::connect(VS_Vertical_SignsUi.okbutton, &QPushButton::clicked, [=, &VS_Vertical_Signs]()
		{
			Original_Data_Cloud1 = true;
		
			updateCSVFromDialogVS_Vertical_Signs("VS_Vertical_Signs.csv", VS_Vertical_SignsUi, matchedFields);

			VS_Vertical_Signs.accept();
		});

	QObject::connect(VS_Vertical_SignsUi.cancelButton, &QPushButton::clicked, [=, &VS_Vertical_Signs]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("founf the original cloud while ** through open match dialog888888888888888");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");

			/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			if (originalCloudCast && originalCloudCast->size() >= 0)
			{
				ErrorFinding("founf the original cloud while ** through open match dialog");
				QString cloudName = Original_cloud_data->getName();
				ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
				removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			}
			else
			{
				ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			}*/

			
			deleteMatchingRowFromCSV("VS_Vertical_Signs.csv", matchedFields);
			VS_Vertical_Signs.reject();

		});


	QObject::connect(VS_Vertical_SignsUi.CopyButton, &QPushButton::clicked, [=, &VS_Vertical_Signs]()
		{
			m_copiedValues_18.clear();

			m_copiedValues_18 << VS_Vertical_SignsUi.lineEdit->text();
			m_copiedValues_18 << VS_Vertical_SignsUi.lineEdit_7->text();
			m_copiedValues_18 << VS_Vertical_SignsUi.comboBox_2->currentText();
			m_copiedValues_18 << VS_Vertical_SignsUi.comboBox_3->currentText();
			m_copiedValues_18 << VS_Vertical_SignsUi.comboBox_4->currentText();
			m_copiedValues_18 << VS_Vertical_SignsUi.comboBox_5->currentText();
			m_copiedValues_18 << VS_Vertical_SignsUi.lineEdit_3->text();
			m_copiedValues_18 << VS_Vertical_SignsUi.lineEdit_4->text();
			m_copiedValues_18 << VS_Vertical_SignsUi.lineEdit_5->text();

			QString copiedText = m_copiedValues_18.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(VS_Vertical_SignsUi.PasteButton, &QPushButton::clicked, [=, &VS_Vertical_Signs]()
		{
			QLineEdit* lineEdit = VS_Vertical_SignsUi.lineEdit;
			QLineEdit* lineEdit7 = VS_Vertical_SignsUi.lineEdit_7;
			QComboBox* comboBox2 = VS_Vertical_SignsUi.comboBox_2;
			QComboBox* comboBox3 = VS_Vertical_SignsUi.comboBox_3;
			QComboBox* comboBox4 = VS_Vertical_SignsUi.comboBox_4;
			QComboBox* comboBox5 = VS_Vertical_SignsUi.comboBox_5;
			QLineEdit* lineEdit3 = VS_Vertical_SignsUi.lineEdit_3;
			QLineEdit* lineEdit4 = VS_Vertical_SignsUi.lineEdit_4;
			QLineEdit* lineEdit5 = VS_Vertical_SignsUi.lineEdit_5;

			
			if (m_copiedValues_18.size() < 9) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_18[0]); // lineEdit_2
			lineEdit7->setText(m_copiedValues_18[1]); // lineEdit_2
			comboBox2->setCurrentText(m_copiedValues_18[2]); // comboBox_2
			comboBox3->setCurrentText(m_copiedValues_18[3]); // comboBox_3
			comboBox4->setCurrentText(m_copiedValues_18[4]); // comboBox_4
			comboBox5->setCurrentText(m_copiedValues_18[5]); // comboBox_5
			lineEdit3->setText(m_copiedValues_18[6]); // lineEdit_3
			lineEdit4->setText(m_copiedValues_18[7]); // lineEdit_4
			lineEdit5->setText(m_copiedValues_18[8]); // lineEdit_5

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_18.join(","));

		});

	VS_Vertical_Signs.exec();
}

void ccPointPickingGenericInterface::openMatchDialogIS_Intersections(const QStringList& matchedFields)
{
	m_active_bool = "bIntersections";

	QDialog IS_Intersections;
	Ui::IS_Intersections IS_IntersectionsUi{};
	IS_IntersectionsUi.setupUi(&IS_Intersections);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"IS_Description",IS_IntersectionsUi.comboBox},
	{"IS_Margin",IS_IntersectionsUi.comboBox_2}
	};

	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{
				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());
			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));
		}
	}
	IS_IntersectionsUi.lineEdit_2->setText(matchedFields.at(0));
	IS_IntersectionsUi.lineEdit->setText(matchedFields.at(1));
	IS_IntersectionsUi.comboBox->setCurrentText(matchedFields.at(2));
	IS_IntersectionsUi.comboBox_2->setCurrentText(matchedFields.at(3));
	IS_IntersectionsUi.lineEdit_3->setText(matchedFields.at(4));
	IS_IntersectionsUi.lineEdit_4->setText(matchedFields.at(5));
	IS_IntersectionsUi.lineEdit_5->setText(matchedFields.at(6));

	QString coordStr = matchedFields.at(6); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	IS_IntersectionsUi.okbutton->setText("Update");
	IS_IntersectionsUi.cancelButton->setText("Delete");

	QObject::connect(IS_IntersectionsUi.okbutton, &QPushButton::clicked, [=, &IS_Intersections]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogIS_Intersections("IS_Intersections.csv", IS_IntersectionsUi, matchedFields);

			IS_Intersections.accept();
		});

	QObject::connect(IS_IntersectionsUi.cancelButton, &QPushButton::clicked, [=, &IS_Intersections]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud 11111111 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");

			/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);
			
			if (originalCloudCast && originalCloudCast->size() >= 0)
			{
				ErrorFinding("founf the original cloud while ** through open match dialog");
				QString cloudName = Original_cloud_data->getName();
				ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
				removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			}
			else
			{
				ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			}*/
			deleteMatchingRowFromCSV("IS_Intersections.csv", matchedFields);
			IS_Intersections.reject();

		});
	QObject::connect(IS_IntersectionsUi.CopyButton, &QPushButton::clicked, [=, &IS_Intersections]()
		{
			m_copiedValues_5.clear();

			m_copiedValues_5 << IS_IntersectionsUi.lineEdit->text();
			m_copiedValues_5 << IS_IntersectionsUi.comboBox->currentText();
			m_copiedValues_5 << IS_IntersectionsUi.comboBox_2->currentText();
			m_copiedValues_5 << IS_IntersectionsUi.lineEdit_3->text();
			m_copiedValues_5 << IS_IntersectionsUi.lineEdit_4->text();

			QString copiedText = m_copiedValues_5.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(IS_IntersectionsUi.PasteButton, &QPushButton::clicked, [=, &IS_Intersections]()
		{
			QLineEdit* lineEdit = IS_IntersectionsUi.lineEdit;
			QLineEdit* lineEdit3 = IS_IntersectionsUi.lineEdit_3;
			QLineEdit* lineEdit4 = IS_IntersectionsUi.lineEdit_4;
			QComboBox* comboBox = IS_IntersectionsUi.comboBox;
			QComboBox* comboBox2 = IS_IntersectionsUi.comboBox_2;

			if (m_copiedValues_5.size() < 5) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_5[0]); // lineEdit_2
			comboBox->setCurrentText(m_copiedValues_5[1]); // comboBox
			comboBox2->setCurrentText(m_copiedValues_5[2]); // comboBox_2
			lineEdit3->setText(m_copiedValues_5[3]); // lineEdit_3
			lineEdit4->setText(m_copiedValues_5[4]);

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_5.join(","));

		});

	IS_Intersections.exec();
}

void ccPointPickingGenericInterface::openMatchDialogLT_Lighting(const QStringList& matchedFields)
{
	m_active_bool = "bLighting";

	QDialog LT_Lighting;
	Ui::LT_Lighting LT_LightingUi{};
	LT_LightingUi.setupUi(&LT_Lighting);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"LG_Type",LT_LightingUi.comboBox_3},
	{"LG_Description",LT_LightingUi.comboBox},
	{"LG_Margin",LT_LightingUi.comboBox_2},
	};

	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{
				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());
			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}


	LT_LightingUi.lineEdit_2->setText(matchedFields.at(0));
	LT_LightingUi.lineEdit->setText(matchedFields.at(1));
	LT_LightingUi.comboBox_3->setCurrentText(matchedFields.at(2));
	LT_LightingUi.comboBox->setCurrentText(matchedFields.at(3));
	LT_LightingUi.comboBox_2->setCurrentText(matchedFields.at(4));
	LT_LightingUi.lineEdit_3->setText(matchedFields.at(5));
	LT_LightingUi.lineEdit_4->setText(matchedFields.at(6));
	LT_LightingUi.lineEdit_5->setText(matchedFields.at(7));

	QString coordStr = matchedFields.at(7); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	LT_LightingUi.okbutton->setText("Update");
	LT_LightingUi.cancelButton->setText("Delete");

	connect(LT_LightingUi.comboBox_3, &QComboBox::currentTextChanged, [&](const QString& selectedType)
		{
			QString currentSection;
			LT_LightingUi.comboBox->clear();

			QFile file("C:\\Required\\MicrostationDB_Madrid.txt");

			if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
			{
				ccLog::Error("Unable to open MicrostationDB_Madrid text file.");
				return;
			}
			QTextStream in(&file);
			while (!in.atEnd())
			{
				QString line = in.readLine().trimmed();

				if (line.startsWith('-'))
				{
					currentSection = line;
				}
				else if ((currentSection == "-LT_Description" && selectedType == "Lighting") ||
					(currentSection == "-TL_Description" && selectedType == "Traffic_lights"))
				{
					LT_LightingUi.comboBox->addItem(line);
				}
			}
		});



	QObject::connect(LT_LightingUi.okbutton, &QPushButton::clicked, [=, &LT_Lighting]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogLT_Lighting("LG_Traffic_lighting.csv", LT_LightingUi, matchedFields);

			LT_Lighting.accept();
		});

	QObject::connect(LT_LightingUi.cancelButton, &QPushButton::clicked, [=, &LT_Lighting]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud 11111111 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");

			/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			if (originalCloudCast && originalCloudCast->size() >= 0)
			{
				ErrorFinding("founf the original cloud while ** through open match dialog");
				QString cloudName = Original_cloud_data->getName();
				ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
				removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			}
			else
			{
				ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			}*/
			deleteMatchingRowFromCSV("LG_Traffic_lighting.csv", matchedFields);
			LT_Lighting.reject();

		});

	QObject::connect(LT_LightingUi.CopyButton, &QPushButton::clicked, [=, &LT_Lighting]()
		{
			m_copiedValues_6.clear();

			m_copiedValues_6 << LT_LightingUi.lineEdit->text();
			m_copiedValues_6 << LT_LightingUi.comboBox_3->currentText();
			m_copiedValues_6 << LT_LightingUi.comboBox->currentText();
			m_copiedValues_6 << LT_LightingUi.comboBox_2->currentText();
			m_copiedValues_6 << LT_LightingUi.lineEdit_3->text();
			m_copiedValues_6 << LT_LightingUi.lineEdit_4->text();

			QString copiedText = m_copiedValues_6.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(LT_LightingUi.PasteButton, &QPushButton::clicked, [=, &LT_Lighting]()
		{
			QLineEdit* lineEdit = LT_LightingUi.lineEdit;
			QLineEdit* lineEdit3 = LT_LightingUi.lineEdit_3;
			QLineEdit* lineEdit4 = LT_LightingUi.lineEdit_4;
			QComboBox* comboBox3 = LT_LightingUi.comboBox_3;
			QComboBox* comboBox = LT_LightingUi.comboBox;
			QComboBox* comboBox2 = LT_LightingUi.comboBox_2;

			if (m_copiedValues_6.size() < 6) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_6[0]); // lineEdit_2
			comboBox3->setCurrentText(m_copiedValues_6[1]);
			comboBox->setCurrentText(m_copiedValues_6[2]); // comboBox
			comboBox2->setCurrentText(m_copiedValues_6[3]); // comboBox_2
			lineEdit3->setText(m_copiedValues_6[4]); // lineEdit_3
			lineEdit4->setText(m_copiedValues_6[5]);

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_6.join(","));


		});

	LT_Lighting.exec();
}

void ccPointPickingGenericInterface::openMatchDialogLK_Links(const QStringList& matchedFields)
{
	m_active_bool = "bLinks";

	QDialog LK_Links;
	Ui::LK_Links LK_LinksUi{};
	LK_LinksUi.setupUi(&LK_Links);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"LK_Margin",LK_LinksUi.comboBox}

	};
	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{
				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());
			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));
		}
	}

	LK_LinksUi.lineEdit_2->setText(matchedFields.at(0));
	LK_LinksUi.lineEdit->setText(matchedFields.at(1));
	LK_LinksUi.comboBox->setCurrentText(matchedFields.at(2));
	LK_LinksUi.lineEdit_3->setText(matchedFields.at(3));
	LK_LinksUi.lineEdit_4->setText(matchedFields.at(4));

	QString coordStr = matchedFields.at(4); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	LK_LinksUi.okbutton->setText("Update");
	LK_LinksUi.cancelButton->setText("Delete");

	QObject::connect(LK_LinksUi.okbutton, &QPushButton::clicked, [=, &LK_Links]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogLK_Links("LK_Links.csv", LK_LinksUi, matchedFields);

			LK_Links.accept();
		});

	QObject::connect(LK_LinksUi.cancelButton, &QPushButton::clicked, [=, &LK_Links]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}


			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud 555555 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");


			deleteMatchingRowFromCSV("LK_Links.csv", matchedFields);
			LK_Links.reject();

		});

	QObject::connect(LK_LinksUi.CopyButton, &QPushButton::clicked, [=, &LK_Links]()
		{
			m_copiedValues_7.clear();

			m_copiedValues_7 << LK_LinksUi.lineEdit->text();
			m_copiedValues_7 << LK_LinksUi.comboBox->currentText();
			m_copiedValues_7 << LK_LinksUi.lineEdit_3->text();

			QString copiedText = m_copiedValues_7.join(",");
			ccLog::Print("Copied values: " + copiedText);;

		});
	QObject::connect(LK_LinksUi.PasteButton, &QPushButton::clicked, [=, &LK_Links]()
		{
			QLineEdit* lineEdit = LK_LinksUi.lineEdit;
			QLineEdit* lineEdit3 = LK_LinksUi.lineEdit_3;

			QComboBox* comboBox = LK_LinksUi.comboBox;


			if (m_copiedValues_7.size() < 3) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_7[0]); // lineEdit_2
			comboBox->setCurrentText(m_copiedValues_7[1]); // comboBox
			lineEdit3->setText(m_copiedValues_7[2]); // lineEdit_5

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_7.join(","));

		});

	LK_Links.exec();
}

void ccPointPickingGenericInterface::openMatchDialogOP_Overpass(const QStringList& matchedFields)
{
	m_active_bool = "bOverpass";

	QDialog OP_Overpass;
	Ui::OP_Overpass OP_OverpassUi{};
	OP_OverpassUi.setupUi(&OP_Overpass);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"OP_Description",OP_OverpassUi.comboBox},
	/*{"OP_Obstacle",OP_OverpassUi.comboBox_2},*/
	};
	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{
				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());
			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}
	OP_OverpassUi.lineEdit_2->setText(matchedFields.at(0));
	OP_OverpassUi.lineEdit->setText(matchedFields.at(1));
	OP_OverpassUi.comboBox->setCurrentText(matchedFields.at(2));
	/*OP_OverpassUi.lineEdit_3->setText(matchedFields.at(3));*/

	if (distance1 > 0.0)
	{
		OP_OverpassUi.lineEdit_3->setText(QString::number(distance1, 'f', 1));
		
	}
	else
	{
		//ccLog::Print("distance is not found");
		OP_OverpassUi.lineEdit_3->setText(matchedFields.at(3));
	}
	/*OP_OverpassUi.comboBox_2->setCurrentText(matchedFields.at(4));*/
	OP_OverpassUi.lineEdit_4->setText(matchedFields.at(4));
	OP_OverpassUi.lineEdit_5->setText(matchedFields.at(5));

	QString coordStr = matchedFields.at(5); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	OP_OverpassUi.okbutton->setText("Update");
	OP_OverpassUi.cancelButton->setText("Delete");

	QObject::connect(OP_OverpassUi.okbutton, &QPushButton::clicked, [=, &OP_Overpass]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogOP_Overpass("OP_Overpass.csv", OP_OverpassUi, matchedFields);

			OP_Overpass.accept();
		});

	QObject::connect(OP_OverpassUi.cancelButton, &QPushButton::clicked, [=, &OP_Overpass]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
			ErrorFinding("Performing the removePointFromOriginalCloud 666666 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");

			/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			if (originalCloudCast && originalCloudCast->size() >= 0)
			{
				ErrorFinding("founf the original cloud while ** through open match dialog");
				QString cloudName = Original_cloud_data->getName();
				ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
				removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			}
			else
			{
				ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			}*/

			deleteMatchingRowFromCSV("OP_Overpass.csv", matchedFields);
			OP_Overpass.reject();

		});
	QObject::connect(OP_OverpassUi.CopyButton, &QPushButton::clicked, [=, &OP_Overpass]()
		{
			m_copiedValues_8.clear();

			m_copiedValues_8 << OP_OverpassUi.lineEdit->text();
			m_copiedValues_8 << OP_OverpassUi.comboBox->currentText();
			m_copiedValues_8 << OP_OverpassUi.lineEdit_3->text();
			/*m_copiedValues_8 << OP_OverpassUi.comboBox_2->currentText();*/
			m_copiedValues_8 << OP_OverpassUi.lineEdit_4->text();

			QString copiedText = m_copiedValues_8.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(OP_OverpassUi.PasteButton, &QPushButton::clicked, [=, &OP_Overpass]()
		{
			QLineEdit* lineEdit = OP_OverpassUi.lineEdit;
			QLineEdit* lineEdit3 = OP_OverpassUi.lineEdit_3;
			QLineEdit* lineEdit4 = OP_OverpassUi.lineEdit_4;
			QComboBox* comboBox = OP_OverpassUi.comboBox;
			/*QComboBox* comboBox2 = OP_OverpassUi.comboBox_2;*/

			if (m_copiedValues_8.size() < 5) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_8[0]); // lineEdit_2
			comboBox->setCurrentText(m_copiedValues_8[1]); // comboBox
			lineEdit3->setText(m_copiedValues_8[2]); // lineEdit_3
			//comboBox2->setCurrentText(m_copiedValues_8[3]); // comboBox_2
			lineEdit4->setText(m_copiedValues_8[3]);

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_8.join(","));

		});

	OP_Overpass.exec();
}

void ccPointPickingGenericInterface::openMatchDialogRC_Railway_crossing(const QStringList& matchedFields)
{
	m_active_bool = "bRailway_crossing";

	QDialog RC_Railway_crossing;
	Ui::RC_Railway_crossing RC_Railway_crossingUi{};
	RC_Railway_crossingUi.setupUi(&RC_Railway_crossing);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	RC_Railway_crossingUi.lineEdit_2->setText(matchedFields.at(0));
	RC_Railway_crossingUi.lineEdit->setText(matchedFields.at(1));
	RC_Railway_crossingUi.lineEdit_4->setText(matchedFields.at(2));
	RC_Railway_crossingUi.lineEdit_5->setText(matchedFields.at(3));

	QString coordStr = matchedFields.at(3); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	RC_Railway_crossingUi.okbutton->setText("Update");
	RC_Railway_crossingUi.cancelButton->setText("Delete");

	QObject::connect(RC_Railway_crossingUi.okbutton, &QPushButton::clicked, [=, &RC_Railway_crossing]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogRC_Railway_crossing("RC_Railway_crossing.csv", RC_Railway_crossingUi, matchedFields);

			RC_Railway_crossing.accept();
		});

	QObject::connect(RC_Railway_crossingUi.cancelButton, &QPushButton::clicked, [=, &RC_Railway_crossing]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud 777777 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");

			/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			if (originalCloudCast && originalCloudCast->size() >= 0)
			{
				ErrorFinding("founf the original cloud while ** through open match dialog");
				QString cloudName = Original_cloud_data->getName();
				ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
				removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			}
			else
			{
				ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			}*/

			deleteMatchingRowFromCSV("RC_Railway_crossing.csv", matchedFields);
			RC_Railway_crossing.reject();

		});

	QObject::connect(RC_Railway_crossingUi.CopyButton, &QPushButton::clicked, [=, &RC_Railway_crossing]()
		{
			m_copiedValues_9.clear();

			m_copiedValues_9 << RC_Railway_crossingUi.lineEdit->text();
			m_copiedValues_9 << RC_Railway_crossingUi.lineEdit_4->text();

			QString copiedText = m_copiedValues_9.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(RC_Railway_crossingUi.PasteButton, &QPushButton::clicked, [=, &RC_Railway_crossing]()
		{
			QLineEdit* lineEdit = RC_Railway_crossingUi.lineEdit;
			QLineEdit* lineEdit4 = RC_Railway_crossingUi.lineEdit_4;
			
			if (m_copiedValues_9.size() < 2) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_9[0]); // lineEdit_2
			lineEdit4->setText(m_copiedValues_9[1]); // lineEdit_3


			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_9.join(","));

		});

	RC_Railway_crossing.exec();


}

void ccPointPickingGenericInterface::openMatchDialogRD_Roundabout(const QStringList& matchedFields)
{
	m_active_bool = "bRoundabout";

	QDialog RD_Roundabout;
	Ui::RD_Roundabout RD_RoundaboutUi{};
	RD_RoundaboutUi.setupUi(&RD_Roundabout);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"RD_Description",RD_RoundaboutUi.comboBox},
	};

	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{
				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());
			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}
	RD_RoundaboutUi.lineEdit_2->setText(matchedFields.at(0));
	RD_RoundaboutUi.lineEdit->setText(matchedFields.at(1));
	RD_RoundaboutUi.comboBox->setCurrentText(matchedFields.at(2));
	RD_RoundaboutUi.lineEdit_3->setText(matchedFields.at(3));
	RD_RoundaboutUi.lineEdit_4->setText(matchedFields.at(4));

	QString coordStr = matchedFields.at(4); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	RD_RoundaboutUi.okbutton->setText("Update");
	RD_RoundaboutUi.cancelButton->setText("Delete");

	QObject::connect(RD_RoundaboutUi.okbutton, &QPushButton::clicked, [=, &RD_Roundabout]()
	{
		Original_Data_Cloud1 = true;
		updateCSVFromDialogRD_Roundabout("RD_Roundabout.csv", RD_RoundaboutUi, matchedFields);

		RD_Roundabout.accept();
	});

	QObject::connect(RD_RoundaboutUi.cancelButton, &QPushButton::clicked, [=, &RD_Roundabout]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
			ErrorFinding("Performing the removePointFromOriginalCloud 888888 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");

			/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			if (originalCloudCast && originalCloudCast->size() >= 0)
			{
				ErrorFinding("founf the original cloud while ** through open match dialog");
				QString cloudName = Original_cloud_data->getName();
				ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
				removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			}
			else
			{
				ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			}*/

			deleteMatchingRowFromCSV("RD_Roundabout.csv", matchedFields);
			RD_Roundabout.reject();

		});

	QObject::connect(RD_RoundaboutUi.CopyButton, &QPushButton::clicked, [=, &RD_Roundabout]()
		{
			m_copiedValues_10.clear();

			m_copiedValues_10 << RD_RoundaboutUi.lineEdit->text();
			m_copiedValues_10 << RD_RoundaboutUi.comboBox->currentText();
			m_copiedValues_10 << RD_RoundaboutUi.lineEdit_3->text();


			QString copiedText = m_copiedValues_10.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(RD_RoundaboutUi.PasteButton, &QPushButton::clicked, [=, &RD_Roundabout]()
		{
			QLineEdit* lineEdit = RD_RoundaboutUi.lineEdit;
			QLineEdit* lineEdit3 = RD_RoundaboutUi.lineEdit_3;
			QComboBox* comboBox = RD_RoundaboutUi.comboBox;


			if (m_copiedValues_10.size() < 3) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_10[0]); // lineEdit_2
			comboBox->setCurrentText(m_copiedValues_10[1]); // comboBox
			lineEdit3->setText(m_copiedValues_10[2]); // lineEdit_3

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_10.join(","));

		});

	RD_Roundabout.exec();

}

void ccPointPickingGenericInterface::openMatchDialogRP_Road_marking_point(const QStringList& matchedFields)
{
	m_active_bool = "bRoad_marking_point";

	QDialog RP_Road_marking_point;
	Ui::RP_Road_marking_point RP_Road_marking_pointUi{};
	RP_Road_marking_pointUi.setupUi(&RP_Road_marking_point);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"RP_Margin",RP_Road_marking_pointUi.comboBox},
	};
	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{

				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());

			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}
	RP_Road_marking_pointUi.lineEdit_2->setText(matchedFields.at(0));
	RP_Road_marking_pointUi.lineEdit->setText(matchedFields.at(1));
	RP_Road_marking_pointUi.lineEdit_3->setText(matchedFields.at(2));
	RP_Road_marking_pointUi.comboBox->setCurrentText(matchedFields.at(3));
	RP_Road_marking_pointUi.lineEdit_4->setText(matchedFields.at(4));
	RP_Road_marking_pointUi.lineEdit_5->setText(matchedFields.at(5));

	QString coordStr = matchedFields.at(5); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	RP_Road_marking_pointUi.okbutton->setText("Update");
	RP_Road_marking_pointUi.cancelButton->setText("Delete");

	QObject::connect(RP_Road_marking_pointUi.okbutton, &QPushButton::clicked, [=, &RP_Road_marking_point]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogRP_Road_marking_point("RP_Road_marking_point.csv", RP_Road_marking_pointUi, matchedFields);

			RP_Road_marking_point.accept();
		});

	QObject::connect(RP_Road_marking_pointUi.cancelButton, &QPushButton::clicked, [=, &RP_Road_marking_point]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud 9999999 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");

			/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			if (originalCloudCast && originalCloudCast->size() >= 0)
			{
				ErrorFinding("founf the original cloud while ** through open match dialog");
				QString cloudName = Original_cloud_data->getName();
				ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
				removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			}
			else
			{
				ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			}*/

			deleteMatchingRowFromCSV("RP_Road_marking_point.csv", matchedFields);
			RP_Road_marking_point.reject();

		});

	QObject::connect(RP_Road_marking_pointUi.CopyButton, &QPushButton::clicked, [=, &RP_Road_marking_point]()
		{
			m_copiedValues_11.clear();

			m_copiedValues_11 << RP_Road_marking_pointUi.lineEdit->text();
			m_copiedValues_11 << RP_Road_marking_pointUi.lineEdit_3->text();
			m_copiedValues_11 << RP_Road_marking_pointUi.comboBox->currentText();
			m_copiedValues_11 << RP_Road_marking_pointUi.lineEdit_4->text();

			QString copiedText = m_copiedValues_11.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(RP_Road_marking_pointUi.PasteButton, &QPushButton::clicked, [=, &RP_Road_marking_point]()
		{
			QLineEdit* lineEdit = RP_Road_marking_pointUi.lineEdit;
			QLineEdit* lineEdit3 = RP_Road_marking_pointUi.lineEdit_3;
			QLineEdit* lineEdit4 = RP_Road_marking_pointUi.lineEdit_4;
			QComboBox* comboBox = RP_Road_marking_pointUi.comboBox;


			if (m_copiedValues_11.size() < 4) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_11[0]); // lineEdit_2
			lineEdit3->setText(m_copiedValues_11[1]); // comboBox_2
			comboBox->setCurrentText(m_copiedValues_11[2]); // comboBox
			lineEdit4->setText(m_copiedValues_11[3]); // lineEdit_3

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_11.join(","));

		});

	RP_Road_marking_point.exec();

}

void ccPointPickingGenericInterface::openMatchDialogSS_Sign_support(const QStringList& matchedFields)
{
	m_active_bool = "bSign_support";

	QDialog SS_Sign_support;
	Ui::SS_Sign_support SS_Sign_supportUi{};
	SS_Sign_supportUi.setupUi(&SS_Sign_support);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"SS_Margin",SS_Sign_supportUi.comboBox},
	{"SS_Post_Type",SS_Sign_supportUi.comboBox_2}
	};

	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{
				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());
			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}

	SS_Sign_supportUi.lineEdit_2->setText(matchedFields.at(0));
	SS_Sign_supportUi.lineEdit->setText(matchedFields.at(1));
	SS_Sign_supportUi.comboBox->setCurrentText(matchedFields.at(2));
	SS_Sign_supportUi.comboBox_2->setCurrentText(matchedFields.at(3));
	/*SS_Sign_supportUi.lineEdit_3->setText(matchedFields.at(4));*/

	if (distance1 > 0.0)
	{
		SS_Sign_supportUi.lineEdit_3->setText(QString::number(distance1, 'f', 1));
		//distance1 = 0.0;
	}
	else
	{
		//ccLog::Print("distance is not found");
		SS_Sign_supportUi.lineEdit_3->setText(matchedFields.at(4));
	}


	SS_Sign_supportUi.lineEdit_4->setText(matchedFields.at(5));
	SS_Sign_supportUi.lineEdit_5->setText(matchedFields.at(6));

	QString coordStr = matchedFields.at(6); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	SS_Sign_supportUi.okbutton->setText("Update");
	SS_Sign_supportUi.cancelButton->setText("Delete");

	QObject::connect(SS_Sign_supportUi.height1, &QToolButton::clicked, [=, &SS_Sign_support]()
		{
			if (Stored_polyline)
			{
				newtargetWin->removeFromOwnDB(Stored_polyline);
				delete Stored_polyline;
				Stored_polyline = nullptr;
			}

			// Retrieve the value from lineEdit_13
			QString lastColumnValue = SS_Sign_supportUi.lineEdit_5->text();

			auto roundToTwoDecimals = [](double number, int decimalPlaces) -> double {
				double multiplier = std::pow(10, decimalPlaces);  // 10^decimalPlaces
				return std::round(number * multiplier) / multiplier;
				};

			// Split the value into X, Y, and Z
			QStringList coordinates = lastColumnValue.split(',');
			if (coordinates.size() == 3) // Ensure the value has exactly three components
			{
				double xRounded = roundToTwoDecimals(coordinates[0].trimmed().toDouble(), 3);
				double yRounded = roundToTwoDecimals(coordinates[1].trimmed().toDouble(), 3);
				double zRounded = roundToTwoDecimals(coordinates[2].trimmed().toDouble(), 3);

				LastX = QString::number(xRounded, 'f', 2);
				LastY = QString::number(yRounded, 'f', 2);
				LastZ = QString::number(zRounded, 'f', 2);

				ccLog::Print(QString("Extracted Coordinates: LastX = %1, LastY = %2, LastZ = %3")
					.arg(LastX)
					.arg(LastY)
					.arg(LastZ));

			}
			else
			{
				ccLog::Error("lineEdit_13 value does not contain valid X, Y, Z coordinates.");
			}
			Original_Data_Cloud1 = true;
			updateCSVFromDialogSS_Sign_support("SS_Sign_support.csv", SS_Sign_supportUi, matchedFields);
			SS_Sign_support.accept();

			countRowsInCSV("SS_Sign_support.csv", Assert_Count, false, false, false);

			addNew = true;
			dis1 = true;
			dis2 = false;
			dis3 = false;
			dis4 = false;
			bSign_support = false;
			reference_point = false;

		});

	QObject::connect(SS_Sign_supportUi.okbutton, &QPushButton::clicked, [=, &SS_Sign_support]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogSS_Sign_support("SS_Sign_support.csv", SS_Sign_supportUi, matchedFields);

			SS_Sign_support.accept();
		});

	QObject::connect(SS_Sign_supportUi.cancelButton, &QPushButton::clicked, [=, &SS_Sign_support]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
			ErrorFinding("Performing the removePointFromOriginalCloud 88888888 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");

			/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			if (originalCloudCast && originalCloudCast->size() >= 0)
			{
				ErrorFinding("founf the original cloud while ** through open match dialog");
				QString cloudName = Original_cloud_data->getName();
				ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
				removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			}
			else
			{
				ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			}*/


			deleteMatchingRowFromCSV("SS_Sign_support.csv", matchedFields);
			SS_Sign_support.reject();

		});

	QObject::connect(SS_Sign_supportUi.CopyButton, &QPushButton::clicked, [=, &SS_Sign_support]()
		{
			m_copiedValues_12.clear();

			m_copiedValues_12 << SS_Sign_supportUi.lineEdit->text();
			m_copiedValues_12 << SS_Sign_supportUi.comboBox->currentText();
			m_copiedValues_12 << SS_Sign_supportUi.comboBox_2->currentText();
			m_copiedValues_12 << SS_Sign_supportUi.lineEdit_3->text();
			m_copiedValues_12 << SS_Sign_supportUi.lineEdit_4->text();


			QString copiedText = m_copiedValues_12.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(SS_Sign_supportUi.PasteButton, &QPushButton::clicked, [=, &SS_Sign_support]()
		{
			QLineEdit* lineEdit = SS_Sign_supportUi.lineEdit;
			QLineEdit* lineEdit3 = SS_Sign_supportUi.lineEdit_3;
			QLineEdit* lineEdit4 = SS_Sign_supportUi.lineEdit_4;
			QComboBox* comboBox = SS_Sign_supportUi.comboBox;
			QComboBox* comboBox2 = SS_Sign_supportUi.comboBox_2;

			if (m_copiedValues_12.size() < 5) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_12[0]); // lineEdit_2
			comboBox->setCurrentText(m_copiedValues_12[1]); // comboBox
			comboBox2->setCurrentText(m_copiedValues_12[2]); // comboBox_2
			lineEdit3->setText(m_copiedValues_12[3]); // lineEdit_3
			lineEdit4->setText(m_copiedValues_12[4]);
			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_12.join(","));

		});

	SS_Sign_support.exec();

}

void ccPointPickingGenericInterface::openMatchDialogTC_Traffic_calming_elements(const QStringList& matchedFields)
{
	m_active_bool = "bTraffic_calming_elements";

	QDialog TC_Traffic_calming_elements;
	Ui::TC_Traffic_calming_elements TC_Traffic_calming_elementsUi{};
	TC_Traffic_calming_elementsUi.setupUi(&TC_Traffic_calming_elements);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"TC_Description",TC_Traffic_calming_elementsUi.comboBox},
	};

	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{
				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());
			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}

	TC_Traffic_calming_elementsUi.lineEdit_2->setText(matchedFields.at(0));
	TC_Traffic_calming_elementsUi.lineEdit->setText(matchedFields.at(1));
	TC_Traffic_calming_elementsUi.comboBox->setCurrentText(matchedFields.at(2));
	TC_Traffic_calming_elementsUi.lineEdit_3->setText(matchedFields.at(3));
	TC_Traffic_calming_elementsUi.lineEdit_4->setText(matchedFields.at(4));

	QString coordStr = matchedFields.at(4); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	TC_Traffic_calming_elementsUi.okbutton->setText("Update");
	TC_Traffic_calming_elementsUi.cancelButton->setText("Delete");

	QObject::connect(TC_Traffic_calming_elementsUi.okbutton, &QPushButton::clicked, [=, &TC_Traffic_calming_elements]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogTC_Traffic_calming_elements("TC_Traffic_calming_elements.csv", TC_Traffic_calming_elementsUi, matchedFields);

			TC_Traffic_calming_elements.accept();
		});

	QObject::connect(TC_Traffic_calming_elementsUi.cancelButton, &QPushButton::clicked, [=, &TC_Traffic_calming_elements]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
			ErrorFinding("Performing the removePointFromOriginalCloud 12121212 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");

			/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			if (originalCloudCast && originalCloudCast->size() >= 0)
			{
				ErrorFinding("founf the original cloud while ** through open match dialog");
				QString cloudName = Original_cloud_data->getName();
				ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
				removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			}
			else
			{
				ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			}*/

			deleteMatchingRowFromCSV("TC_Traffic_calming_elements.csv", matchedFields);
			TC_Traffic_calming_elements.reject();

		});

	QObject::connect(TC_Traffic_calming_elementsUi.CopyButton, &QPushButton::clicked, [=, &TC_Traffic_calming_elements]()
		{
			m_copiedValues_13.clear();

			m_copiedValues_13 << TC_Traffic_calming_elementsUi.lineEdit->text();
			m_copiedValues_13 << TC_Traffic_calming_elementsUi.comboBox->currentText();
			m_copiedValues_13 << TC_Traffic_calming_elementsUi.lineEdit_3->text();

			QString copiedText = m_copiedValues_13.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(TC_Traffic_calming_elementsUi.PasteButton, &QPushButton::clicked, [=, &TC_Traffic_calming_elements]()
		{
			QLineEdit* lineEdit = TC_Traffic_calming_elementsUi.lineEdit;
			QLineEdit* lineEdit3 = TC_Traffic_calming_elementsUi.lineEdit_3;

			QComboBox* comboBox = TC_Traffic_calming_elementsUi.comboBox;


			if (m_copiedValues_13.size() < 3) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_13[0]); // lineEdit_2
			comboBox->setCurrentText(m_copiedValues_13[1]); // comboBox
			lineEdit3->setText(m_copiedValues_13[2]); // lineEdit_3

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_13.join(","));

		});

	TC_Traffic_calming_elements.exec();
}

void ccPointPickingGenericInterface::openMatchDialogTL_Traffic_lights(const QStringList& matchedFields)
{
	m_active_bool = "bTraffic_lights";

	QDialog TL_Traffic_lights;
	Ui::TL_Traffic_lights TL_Traffic_lightsUi{};
	TL_Traffic_lightsUi.setupUi(&TL_Traffic_lights);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"TL_Description",TL_Traffic_lightsUi.comboBox},
	{"TL_Margin",TL_Traffic_lightsUi.comboBox_2},
	};

	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{
				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());
			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}

	TL_Traffic_lightsUi.lineEdit_2->setText(matchedFields.at(0));
	TL_Traffic_lightsUi.lineEdit->setText(matchedFields.at(1));
	TL_Traffic_lightsUi.comboBox->setCurrentText(matchedFields.at(2));
	TL_Traffic_lightsUi.comboBox_2->setCurrentText(matchedFields.at(3));
	TL_Traffic_lightsUi.lineEdit_3->setText(matchedFields.at(4));
	TL_Traffic_lightsUi.lineEdit_4->setText(matchedFields.at(5));
	TL_Traffic_lightsUi.lineEdit_5->setText(matchedFields.at(6));

	QString coordStr = matchedFields.at(6); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	TL_Traffic_lightsUi.okbutton->setText("Update");
	TL_Traffic_lightsUi.cancelButton->setText("Delete");

	QObject::connect(TL_Traffic_lightsUi.okbutton, &QPushButton::clicked, [=, &TL_Traffic_lights]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogTL_Traffic_lights("TL_Traffic_lights.csv", TL_Traffic_lightsUi, matchedFields);

			TL_Traffic_lights.accept();
		});

	QObject::connect(TL_Traffic_lightsUi.cancelButton, &QPushButton::clicked, [=, &TL_Traffic_lights]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog111");
			ErrorFinding("Performing the removePointFromOriginalCloud 131313 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");

			/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			if (originalCloudCast && originalCloudCast->size() >= 0)
			{
				ErrorFinding("founf the original cloud while ** through open match dialog");
				QString cloudName = Original_cloud_data->getName();
				ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog22222");
				removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			}
			else
			{
				ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			}*/

			deleteMatchingRowFromCSV("TL_Traffic_lights.csv", matchedFields);
			TL_Traffic_lights.reject();

		});

	QObject::connect(TL_Traffic_lightsUi.CopyButton, &QPushButton::clicked, [=, &TL_Traffic_lights]()
		{
			m_copiedValues_14.clear();

			m_copiedValues_14 << TL_Traffic_lightsUi.lineEdit->text();
			m_copiedValues_14 << TL_Traffic_lightsUi.comboBox->currentText();
			m_copiedValues_14 << TL_Traffic_lightsUi.comboBox_2->currentText();
			m_copiedValues_14 << TL_Traffic_lightsUi.lineEdit_3->text();
			m_copiedValues_14 << TL_Traffic_lightsUi.lineEdit_4->text();

			QString copiedText = m_copiedValues_14.join(",");
			ccLog::Print("Copied values: " + copiedText);


		});
	QObject::connect(TL_Traffic_lightsUi.PasteButton, &QPushButton::clicked, [=, &TL_Traffic_lights]()
		{
			QLineEdit* lineEdit = TL_Traffic_lightsUi.lineEdit;
			QLineEdit* lineEdit3 = TL_Traffic_lightsUi.lineEdit_3;
			QLineEdit* lineEdit4 = TL_Traffic_lightsUi.lineEdit_4;
			QComboBox* comboBox = TL_Traffic_lightsUi.comboBox;
			QComboBox* comboBox2 = TL_Traffic_lightsUi.comboBox_2;

			if (m_copiedValues_14.size() < 5) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_14[0]); // lineEdit_2
			comboBox->setCurrentText(m_copiedValues_14[1]); // comboBox
			comboBox2->setCurrentText(m_copiedValues_14[2]); // comboBox_2
			lineEdit3->setText(m_copiedValues_14[3]); // lineEdit_3
			lineEdit4->setText(m_copiedValues_14[4]); // lineEdit_4

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_14.join(","));

		});

	TL_Traffic_lights.exec();

}

void ccPointPickingGenericInterface::openMatchDialogVM_Variable_message_panel(const QStringList& matchedFields)
{
	m_active_bool = "bVariable_message_panel";

	QDialog VM_Variable_message_panel;
	Ui::VM_Variable_message_panel VM_Variable_message_panelUi{};
	VM_Variable_message_panelUi.setupUi(&VM_Variable_message_panel);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	VM_Variable_message_panelUi.lineEdit_2->setText(matchedFields.at(0));
	VM_Variable_message_panelUi.lineEdit->setText(matchedFields.at(1));
	VM_Variable_message_panelUi.lineEdit_3->setText(matchedFields.at(2));
	VM_Variable_message_panelUi.lineEdit_4->setText(matchedFields.at(3));

	QString coordStr = matchedFields.at(3); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	VM_Variable_message_panelUi.okbutton->setText("Update");
	VM_Variable_message_panelUi.cancelButton->setText("Delete");

	QObject::connect(VM_Variable_message_panelUi.okbutton, &QPushButton::clicked, [=, &VM_Variable_message_panel]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogVM_Variable_message_panel("VM_Variable_message_panel.csv", VM_Variable_message_panelUi, matchedFields);

			VM_Variable_message_panel.accept();
		});

	QObject::connect(VM_Variable_message_panelUi.cancelButton, &QPushButton::clicked, [=, &VM_Variable_message_panel]() {
		if (m_currentBoundingBox)
		{
			m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
			m_currentBoundingBox = nullptr;
		}

		ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
		ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
		ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

		ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog111");
		removePointFromTempCloud(Temporary_cloud_data, x, y, z);
		ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog22");
		ErrorFinding("Performing the removePointFromOriginalCloud 6666666111111111 while ** through open match dialog");
		removePointFromOriginalCloud(Original_cloud_data, x, y, z);
		ErrorFinding("found the original cloud while ** through open match dialog and removed the points");

		/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

		if (originalCloudCast && originalCloudCast->size() >= 0)
		{
			ErrorFinding("founf the original cloud while ** through open match dialog333");
			QString cloudName = Original_cloud_data->getName();
			ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog4444");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
		}
		else
		{
			ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
		}*/

		deleteMatchingRowFromCSV("VM_Variable_message_panel.csv", matchedFields);
		VM_Variable_message_panel.reject();
		});

	QObject::connect(VM_Variable_message_panelUi.CopyButton, &QPushButton::clicked, [=, &VM_Variable_message_panel]()
		{
			m_copiedValues_15.clear();

			m_copiedValues_15 << VM_Variable_message_panelUi.lineEdit->text();
			m_copiedValues_15 << VM_Variable_message_panelUi.lineEdit_3->text();

			QString copiedText = m_copiedValues_15.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(VM_Variable_message_panelUi.PasteButton, &QPushButton::clicked, [=, &VM_Variable_message_panel]()
		{
			QLineEdit* lineEdit = VM_Variable_message_panelUi.lineEdit;
			QLineEdit* lineEdit3 = VM_Variable_message_panelUi.lineEdit_3;

			if (m_copiedValues_15.size() < 2) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_15[0]); // lineEdit_2
			lineEdit3->setText(m_copiedValues_15[1]); // lineEdit_3

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_15.join(","));

		});

	VM_Variable_message_panel.exec();

}

void ccPointPickingGenericInterface::openMatchDialogVL_Vertical_reflector(const QStringList& matchedFields)
{
	m_active_bool = "bVertical_reflector";

	QDialog VL_Vertical_reflector;
	Ui::VL_Vertical_reflector VL_Vertical_reflectorUi{};
	VL_Vertical_reflectorUi.setupUi(&VL_Vertical_reflector);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"VL_Description",VL_Vertical_reflectorUi.comboBox},
	{"VL_Margin",VL_Vertical_reflectorUi.comboBox_2},
	};

	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{
				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());
			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}
	VL_Vertical_reflectorUi.lineEdit_2->setText(matchedFields.at(0));
	VL_Vertical_reflectorUi.lineEdit->setText(matchedFields.at(1));
	VL_Vertical_reflectorUi.comboBox->setCurrentText(matchedFields.at(2));
	VL_Vertical_reflectorUi.comboBox_2->setCurrentText(matchedFields.at(3));
	VL_Vertical_reflectorUi.lineEdit_4->setText(matchedFields.at(4));
	VL_Vertical_reflectorUi.lineEdit_5->setText(matchedFields.at(5));

	QString coordStr = matchedFields.at(5); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	VL_Vertical_reflectorUi.okbutton->setText("Update");
	VL_Vertical_reflectorUi.cancelButton->setText("Delete");

	QObject::connect(VL_Vertical_reflectorUi.okbutton, &QPushButton::clicked, [=, &VL_Vertical_reflector]()
		{
			Original_Data_Cloud1 = true;
			updateCSVFromDialogVL_Vertical_reflector("VL_Vertical_reflector.csv", VL_Vertical_reflectorUi, matchedFields);

			VL_Vertical_reflector.accept();
		});

	QObject::connect(VL_Vertical_reflectorUi.cancelButton, &QPushButton::clicked, [=, &VL_Vertical_reflector]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud 5151511111 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");

			/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			if (originalCloudCast && originalCloudCast->size() >= 0)
			{
				ErrorFinding("founf the original cloud while ** through open match dialog");
				QString cloudName = Original_cloud_data->getName();
				ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
				removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			}
			else
			{
				ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			}*/

			deleteMatchingRowFromCSV("VL_Vertical_reflector.csv", matchedFields);
			VL_Vertical_reflector.reject();

		});

	QObject::connect(VL_Vertical_reflectorUi.CopyButton, &QPushButton::clicked, [=, &VL_Vertical_reflector]()
		{
			m_copiedValues_16.clear();

			m_copiedValues_16 << VL_Vertical_reflectorUi.lineEdit->text();
			m_copiedValues_16 << VL_Vertical_reflectorUi.comboBox->currentText();
			m_copiedValues_16 << VL_Vertical_reflectorUi.comboBox_2->currentText();
			m_copiedValues_16 << VL_Vertical_reflectorUi.lineEdit_4->text();

			QString copiedText = m_copiedValues_16.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});

	QObject::connect(VL_Vertical_reflectorUi.PasteButton, &QPushButton::clicked, [=, &VL_Vertical_reflector]()
		{
			QLineEdit* lineEdit = VL_Vertical_reflectorUi.lineEdit;
			QLineEdit* lineEdit4 = VL_Vertical_reflectorUi.lineEdit_4;

			QComboBox* comboBox = VL_Vertical_reflectorUi.comboBox;
			QComboBox* comboBox2 = VL_Vertical_reflectorUi.comboBox_2;

			if (m_copiedValues_16.size() < 4) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_16[0]); // lineEdit_2
			comboBox->setCurrentText(m_copiedValues_16[1]); // comboBox
			comboBox2->setCurrentText(m_copiedValues_16[2]); // comboBox_2
			lineEdit4->setText(m_copiedValues_16[3]); // lineEdit_3

			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_16.join(","));


		});

	VL_Vertical_reflector.exec();
}

void ccPointPickingGenericInterface::openMatchDialogMS_Milestones(const QStringList& matchedFields)
{
	m_active_bool = "bMilestones";

	QDialog MS_Milestones;
	Ui::MS_Milestones MS_MilestonesUi{};
	MS_MilestonesUi.setupUi(&MS_Milestones);

	QString indexFromCSVStr = matchedFields.at(0).trimmed();
	bool conversionOk;
	CCVector3 targetedPoint;
	int indexFromCSV = indexFromCSVStr.toInt(&conversionOk);

	QMap<QString, QComboBox*> comboBoxMap = {
	{"MS_Margin",MS_MilestonesUi.comboBox},
	};

	for (auto i = comboBoxMap.begin(); i != comboBoxMap.end(); ++i)
	{
		QString category = i.key();
		QComboBox* comboBox = i.value();

		if (categoryMap.contains(category))
		{
			comboBox->clear();
			comboBox->addItems(categoryMap[category]);

			QMetaObject::invokeMethod(comboBox, "showPopup", Qt::QueuedConnection);
			if (comboBox->count() > 0)
			{
				comboBox->setCurrentIndex(0);
				emit comboBox->currentIndexChanged(comboBox->currentText());
			}

		}
		else
		{
			ccLog::Error(QString("Category %1 not found in file.").arg(category));

		}
	}

	MS_MilestonesUi.lineEdit_2->setText(matchedFields.at(0));
	MS_MilestonesUi.lineEdit->setText(matchedFields.at(1));
	MS_MilestonesUi.comboBox->setCurrentText(matchedFields.at(2));
	MS_MilestonesUi.lineEdit_3->setText(matchedFields.at(3));
	MS_MilestonesUi.lineEdit_4->setText(matchedFields.at(4));
	MS_MilestonesUi.lineEdit_5->setText(matchedFields.at(5));

	QString coordStr = matchedFields.at(5); // Or whatever index holds the coordinate string
	QStringList coords = coordStr.split(',');

	double x;
	double y;
	double z;

	if (coords.size() == 3)
	{
		bool okX, okY, okZ;

		x = coords[0].toDouble(&okX) + scaleX;
		y = coords[1].toDouble(&okY) + scaleY;
		z = coords[2].toDouble(&okZ) + scaleZ;
	}
	else
	{
		ccLog::Warning("[WARNING] Coordinate string is not in expected format (x,y,z).");
	}

	MS_MilestonesUi.okbutton->setText("Update");
	MS_MilestonesUi.cancelButton->setText("Delete");

	QObject::connect(MS_MilestonesUi.okbutton, &QPushButton::clicked, [=, &MS_Milestones]()
	{
		Original_Data_Cloud1 = true;
		updateCSVFromDialogMS_Milestones("MS_Milestones.csv", MS_MilestonesUi, matchedFields);

		MS_Milestones.accept();
	});

	QObject::connect(MS_MilestonesUi.cancelButton, &QPushButton::clicked, [=, &MS_Milestones]()
		{
			if (m_currentBoundingBox)
			{
				m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
				m_currentBoundingBox = nullptr;
			}

			ccLog::Print(QString("[DEBUG] Original_cloud_data is %1").arg(Original_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("[DEBUG] Temporary_cloud_data is %1").arg(Temporary_cloud_data ? "VALID" : "NULL"));
			ccLog::Print(QString("passed converted global coordinates to local coordinates %1, %2, %3").arg(x).arg(y).arg(z));

			ErrorFinding("Performing the removePointFromTempCloud while ** through open match dialog");
			removePointFromTempCloud(Temporary_cloud_data, x, y, z);
			ErrorFinding("Performing the removePointFromOriginalCloud 45454545 while ** through open match dialog");
			removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			ErrorFinding("found the original cloud while ** through open match dialog and removed the points");

			/*ccPointCloud* originalCloudCast = dynamic_cast<ccPointCloud*>(Original_cloud_data);

			if (originalCloudCast && originalCloudCast->size() >= 0)
			{
				ErrorFinding("founf the original cloud while ** through open match dialog");
				QString cloudName = Original_cloud_data->getName();
				ErrorFinding("Performing the removePointFromOriginalCloud while ** through open match dialog");
				removePointFromOriginalCloud(Original_cloud_data, x, y, z);
			}
			else
			{
				ccLog::Print("[DEBUG] Original cloud is NULL or empty — skipping removal.");
			}*/

			deleteMatchingRowFromCSV("MS_Milestones.csv", matchedFields);
			MS_Milestones.reject();

		});

	QObject::connect(MS_MilestonesUi.CopyButton, &QPushButton::clicked, [=, &MS_Milestones]()
		{
			m_copiedValues_17.clear();

			m_copiedValues_17 << MS_MilestonesUi.lineEdit->text();
			m_copiedValues_17 << MS_MilestonesUi.comboBox->currentText();
			m_copiedValues_17 << MS_MilestonesUi.lineEdit_3->text();
			m_copiedValues_17 << MS_MilestonesUi.lineEdit_4->text();

			QString copiedText = m_copiedValues_17.join(",");
			ccLog::Print("Copied values: " + copiedText);

		});
	QObject::connect(MS_MilestonesUi.PasteButton, &QPushButton::clicked, [=, &MS_Milestones]()
		{
			QLineEdit* lineEdit = MS_MilestonesUi.lineEdit;
			QComboBox* comboBox = MS_MilestonesUi.comboBox;
			QLineEdit* lineEdit3 = MS_MilestonesUi.lineEdit_3;
			QLineEdit* lineEdit4 = MS_MilestonesUi.lineEdit_4;

			if (m_copiedValues_17.size() < 4) // We expect 6 copied values (lineEdit2, lineEdit3, comboBoxes)
			{
				ccLog::Error("Not enough copied values to paste.");
				return;
			}

			lineEdit->setText(m_copiedValues_17[0]); // lineEdit_2
			comboBox->setCurrentText(m_copiedValues_17[1]); // comboBox
			lineEdit3->setText(m_copiedValues_17[2]); // lineEdit_3
			lineEdit4->setText(m_copiedValues_17[3]);
			// Optionally, you can log the pasted values
			ccLog::Print("Pasted values: " + m_copiedValues_17.join(","));

		});

	MS_Milestones.exec();
}



void ccPointPickingGenericInterface::updateCSVFromDialogAC_Access(const QString& fileName, const Ui::AC_Access& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file =  fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open AC_Access( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox->currentText(),
				ui.comboBox_2->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_4->text())
			};

			if (newLineFields.size() != 6)
			{
				ccLog::Error("Invalid number of columns! Expected 6 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}

}

void ccPointPickingGenericInterface::updateCSVFromDialogEP_Extra_paved_area(const QString& fileName, const Ui::EP_Extra_paved_area& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open EP_Extra_paved_area( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox->currentText(),
				ui.comboBox_2->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_5->text())
			};

			if (newLineFields.size() != 6)
			{
				ccLog::Error("Invalid number of columns! Expected 6 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogDS_Downspout(const QString& fileName, const Ui::DS_Downspout& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open DS_Downspout( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_4->text())
			};

			if (newLineFields.size() != 5)
			{
				ccLog::Error("Invalid number of columns! Expected 5 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogHP_Horizontal_reflector_point(const QString& fileName, const Ui::HP_Horizontal_reflector_point& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open HP_Horizontal_reflector_point( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox->currentText(),
				ui.comboBox_2->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_4->text())
			};

			if (newLineFields.size() != 6)
			{
				ccLog::Error("Invalid number of columns! Expected 6 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogVS_Vertical_Signs(const QString& fileName, const Ui::VS_Vertical_Signs& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open VS_Vertical_Signs( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Helper lambda to check if a field is empty or equals "SELECT" (case-insensitive)
			auto isEmptyOrSelect = [](const QString& text) -> bool {
				QString trimmed = text.trimmed();
				return trimmed.isEmpty() || trimmed.compare("SELECT", Qt::CaseInsensitive) == 0;
				};

			if (isEmptyOrSelect(ui.lineEdit_7->text()))
			{
				QMessageBox::warning(nullptr,
					"Missing Fields",
					"Please fill in all mandatory fields (fields cannot be empty or 'SELECT') before saving.");
				return;
			}

			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				sanitizeText(ui.lineEdit_7->text()),
				ui.comboBox_2->currentText(),
				ui.comboBox_3->currentText(),
				ui.comboBox_4->currentText(),
				ui.comboBox_5->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_4->text()),
				sanitizeText(ui.lineEdit_5->text()),
				sanitizeText(ui.lineEdit_6->text())
			};

			if (newLineFields.size() != 11)
			{
				ccLog::Error("Invalid number of columns! Expected 11 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));


			QString xyzText = sanitizeText(ui.lineEdit_6->text());
			QStringList xyzParts = xyzText.split(',');

			if (xyzParts.size() >= 3)
			{
				bool okX, okY, okZ;
				double targetX = xyzParts[0].toDouble(&okX);
				double targetY = xyzParts[1].toDouble(&okY);
				double targetZ = xyzParts[2].toDouble(&okZ);

				ccLog::Print(QString("[PointColorUpdate] Parsed coords from lineEdit_13: X=%1 Y=%2 Z=%3")
					.arg(targetX).arg(targetY).arg(targetZ));

				if (okX && okY && okZ)
				{
					const ccColor::Rgb newColor(0, 255, 0); // Pink
					const ccColor::Rgb whiteColor = ccColor::white;
					const double epsilon = 0.05;

					// Choose the available original cloud
					ccPointCloud* originalCloud = Original_cloud_data ? Original_cloud_data : Reference_Original_cloud_data;

					if (!originalCloud)
					{
						ccLog::Warning("[PointColorUpdate] Both Original_cloud_data and Reference_Original_cloud_data are null.");
					}

					// Both clouds to process
					std::vector<ccPointCloud*> clouds = { originalCloud, Temporary_cloud_data };

					int totalColoredPoints = 0;

					for (ccPointCloud* cloud : clouds)
					{
						if (!cloud)
							continue;

						if (!cloud->hasColors())
						{
							if (!cloud->resizeTheRGBTable())
							{
								ccLog::Warning(QString("Error in the buffering values for cloud '%1'").arg(cloud->getName()));
								continue;
							}
							cloud->showColors(true);
						}

						int coloredPoints = 0;

						ccLog::Print(QString("the number of clouds %1").arg(cloud->size()));

						for (unsigned i = 0; i < cloud->size(); ++i)
						{
							const CCVector3* point = cloud->getPoint(i);
							CCVector3d globalPoint = cloud->toGlobal3d<PointCoordinateType>(*point);

							ccLog::Print(QString("Checking point %1 in cloud '%2': X=%3 Y=%4 Z=%5")
								.arg(i).arg(cloud->getName())
								.arg(globalPoint.x).arg(globalPoint.y).arg(globalPoint.z));

							ccLog::Print(QString("Target: X=%1 Y=%2 Z=%3").arg(targetX).arg(targetY).arg(targetZ));

							if (qAbs(globalPoint.x - targetX) < epsilon &&
								qAbs(globalPoint.y - targetY) < epsilon &&
								qAbs(globalPoint.z - targetZ) < epsilon)
							{

								ccLog::Print(QString("[Debug] Match found at index %1 in cloud '%2': X=%3 Y=%4 Z=%5")
									.arg(i).arg(cloud->getName())
									.arg(globalPoint.x).arg(globalPoint.y).arg(globalPoint.z));

								const ccColor::Rgb& currentColor = cloud->getPointColor(i);
								if (currentColor.r == whiteColor.r &&
									currentColor.g == whiteColor.g &&
									currentColor.b == whiteColor.b)
								{
									cloud->setPointColor(i, newColor);
									++coloredPoints;
								}
								else
								{
									ccLog::Print("the current color is not equal to white");
								}
							}
							else
							{
								ccLog::Print("Error in the buffering values");
							}
						}

						if (coloredPoints > 0)
						{
							ccLog::Print(QString("[PointColorUpdate] Colored %1 point(s) in cloud '%2'.")
								.arg(coloredPoints).arg(cloud->getName()));

							cloud->showColors(true);
							cloud->prepareDisplayForRefresh_recursive();

							totalColoredPoints += coloredPoints;

							// Make sure display is assigned
							if (!cloud->getDisplay())
							{
								if (cloud == Temporary_cloud_data && newtargetWin)
									cloud->setDisplay(newtargetWin);
								else if (cloud == originalCloud && m_associatedWin)
									cloud->setDisplay(m_associatedWin);
							}
						}
					}

					// Refresh both windows
					if (m_associatedWin)
					{
						ccLog::Print("[PointColorUpdate] Redrawing m_associatedWin.");
						m_associatedWin->redraw();
					}
					else
					{
						ccLog::Warning("[PointColorUpdate] m_associatedWin is null.");
					}

					if (newtargetWin && newtargetWin->getUniqueID() == 3)
					{
						ccLog::Print("[PointColorUpdate] Redrawing newTargetWin.");
						newtargetWin->redraw();
					}
					else if (!newtargetWin)
					{
						ccLog::Warning("[PointColorUpdate] newtargetWin is null.");
					}
				}
				else
				{
					ccLog::Warning("[PointColorUpdate] Failed to convert XYZ coordinates.");
				}
			}
			else
			{
				ccLog::Warning("[PointColorUpdate] xyzParts does not contain 3 values.");
			}
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogIS_Intersections(const QString& fileName, const Ui::IS_Intersections& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open IS_Intersections( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox->currentText(),
				ui.comboBox_2->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_4->text()),
				sanitizeText(ui.lineEdit_5->text())
			};

			if (newLineFields.size() != 7)
			{
				ccLog::Error("Invalid number of columns! Expected 6 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogLT_Lighting(const QString& fileName, const Ui::LT_Lighting& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open LG_Traffic_lighting( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox_3->currentText(),
				ui.comboBox->currentText(),
				ui.comboBox_2->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_4->text()),
				sanitizeText(ui.lineEdit_5->text())
			};

			if (newLineFields.size() != 8)
			{
				ccLog::Error("Invalid number of columns! Expected 6 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogLK_Links(const QString& fileName, const Ui::LK_Links& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open LK_Links( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_4->text())
			};

			if (newLineFields.size() != 5)
			{
				ccLog::Error("Invalid number of columns! Expected 6 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogOP_Overpass(const QString& fileName, const Ui::OP_Overpass& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open OP_Overpass( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				/*ui.comboBox_2->currentText(),*/
				sanitizeText(ui.lineEdit_4->text()),
				sanitizeText(ui.lineEdit_5->text())
			};

			if (newLineFields.size() != 6)
			{
				ccLog::Error("Invalid number of columns! Expected 7 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogRC_Railway_crossing(const QString& fileName, const Ui::RC_Railway_crossing& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open RC_Railway_crossing( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				sanitizeText(ui.lineEdit_4->text()),
				sanitizeText(ui.lineEdit_5->text())
			};

			if (newLineFields.size() != 4)
			{
				ccLog::Error("Invalid number of columns! Expected 4 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogRD_Roundabout(const QString& fileName, const Ui::RD_Roundabout& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open RD_Roundabout( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_4->text())
			};

			if (newLineFields.size() != 5)
			{
				ccLog::Error("Invalid number of columns! Expected 5 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogRP_Road_marking_point(const QString& fileName, const Ui::RP_Road_marking_point& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open RP_Road_marking_point( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				sanitizeText(ui.lineEdit_3->text()),
				ui.comboBox->currentText(),
				sanitizeText(ui.lineEdit_4->text()),
				sanitizeText(ui.lineEdit_5->text())
			};

			if (newLineFields.size() != 6)
			{
				ccLog::Error("Invalid number of columns! Expected 6 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogSS_Sign_support(const QString& fileName, const Ui::SS_Sign_support& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open SS_Sign_support( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox->currentText(),
				ui.comboBox_2->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_4->text()),
				sanitizeText(ui.lineEdit_5->text())
			};

			if (newLineFields.size() != 7)
			{
				ccLog::Error("Invalid number of columns! Expected 6 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogTC_Traffic_calming_elements(const QString& fileName, const Ui::TC_Traffic_calming_elements& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open TC_Traffic_calming_elements( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_4->text())
			};

			if (newLineFields.size() != 5)
			{
				ccLog::Error("Invalid number of columns! Expected 5 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogTL_Traffic_lights(const QString& fileName, const Ui::TL_Traffic_lights& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open TL_Traffic_lights( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox->currentText(),
				ui.comboBox_2->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_4->text()),
				sanitizeText(ui.lineEdit_5->text())
			};

			if (newLineFields.size() != 7)
			{
				ccLog::Error("Invalid number of columns! Expected 6 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogVM_Variable_message_panel(const QString& fileName, const Ui::VM_Variable_message_panel& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open VM_Variable_message_panel( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_4->text())
			};

			if (newLineFields.size() != 4)
			{
				ccLog::Error("Invalid number of columns! Expected 4 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogVL_Vertical_reflector(const QString& fileName, const Ui::VL_Vertical_reflector& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open VL_Vertical_reflector( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox->currentText(),
				ui.comboBox_2->currentText(),
				sanitizeText(ui.lineEdit_4->text()),
				sanitizeText(ui.lineEdit_5->text())
			};

			if (newLineFields.size() != 6)
			{
				ccLog::Error("Invalid number of columns! Expected 6 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}

void ccPointPickingGenericInterface::updateCSVFromDialogMS_Milestones(const QString& fileName, const Ui::MS_Milestones& ui, const QStringList& matchedFields)
{
	auto sanitizeText = [](const QString& text)->QString
		{
			return text.simplified(); // Removes extra spaces and newlines
		};

	QString check_file = selected_Path + "/" + fileName;
	/*QString check_file = fileName;*/

	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open MS_Milestones( CSV file for reading.");
		return;
	}

	QStringList fileContent;
	QTextStream in(&file);

	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		// Check if the current line matches the given matchedFields based on the last three columns
		if (fields.size() >= 1 && fields.last().trimmed() == matchedFields.last().trimmed())
		{
			// Create the new line with updated values from the dialog
			QStringList newLineFields =
			{ sanitizeText(ui.lineEdit_2->text()),
				sanitizeText(ui.lineEdit->text()),
				ui.comboBox->currentText(),
				sanitizeText(ui.lineEdit_3->text()),
				sanitizeText(ui.lineEdit_4->text()),
				sanitizeText(ui.lineEdit_5->text())
			};

			if (newLineFields.size() != 6)
			{
				ccLog::Error("Invalid number of columns! Expected 6 columns.");
				file.close();
				return;
			}

			fileContent.append(newLineFields.join(";"));
		}
		else
		{
			fileContent.append(line);
		}
	}
	file.close();

	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream out(&file);
		for (const QString& line : fileContent)
		{
			out << line << "\n";
		}
		file.close();
		ccLog::Print("CSV file updated successfully.");
	}
	else
	{
		ccLog::Error("Failed to open CSV file for writing.");
	}
}


void ccPointPickingGenericInterface::onReferenceZoomClicked()
{
	if (!m_associatedWin)
		return;

	if (m_currentBoundingBox)
	{
		m_associatedWin->removeFromOwnDB(m_currentBoundingBox);
		m_currentBoundingBox = nullptr;
		m_associatedWin->redraw();
	}

	// Create a bounding box around the selected coordinates
	CCVector3 minCorner(m_selectedX - 0.5, m_selectedY - 0.5, m_selectedZ - 0.5);
	CCVector3 maxCorner(m_selectedX + 0.5, m_selectedY + 0.5, m_selectedZ + 0.5);

	CCVector3d globalShift(scaleX, scaleY, scaleZ);

	CCVector3 globalminCorner(
		static_cast<float>(minCorner.x - globalShift.x),
		static_cast<float>(minCorner.y - globalShift.y),
		static_cast<float>(minCorner.z - globalShift.z)
	);

	CCVector3 globalmaxCorner(
		static_cast<float>(maxCorner.x - globalShift.x),
		static_cast<float>(maxCorner.y - globalShift.y),
		static_cast<float>(maxCorner.z - globalShift.z)
	);

	CCVector3 min(m_selectedX - 25.5, m_selectedY - 25.5, m_selectedZ - 25.5);
	CCVector3 max(m_selectedX + 25.5, m_selectedY + 25.5, m_selectedZ + 25.5);

	minCorner_1 = min;
	maxCorner_1 = max;

	ccLog::Print(QString("MinCorner value is (%1, %2, %3)").arg(minCorner_1.x)
		.arg(minCorner_1.y)
		.arg(minCorner_1.z));

	ccLog::Print(QString("MaxCorner value is (%1, %2, %3)").arg(maxCorner_1.x)
		.arg(maxCorner_1.y)
		.arg(maxCorner_1.z));

	// Create the bounding box and add it to the display
	ccBox* boundingBox = new ccBox(maxCorner - minCorner, nullptr, "Bounding Box");
	ccGLMatrix boxTrans;
	boxTrans.setTranslation((minCorner + maxCorner) / 2.0);
	boundingBox->setGLTransformation(boxTrans);

	boundingBox->setColor(ccColor::green);
	boundingBox->showWired(true);
	boundingBox->showNormals(false);

	boundingBox->setVisible(false);
	boundingBox->setDisplay(m_associatedWin);

	m_BoundingBox = boundingBox;
	m_currentBoundingBox = boundingBox;

	m_associatedWin->addToOwnDB(boundingBox);
	m_associatedWin->redraw();

	zoomToBoundingBox(minCorner, maxCorner);
}

void ccPointPickingGenericInterface::handleMatchFound(const QStringList& matchedFields)
{
	if (bAccess)
	{
		openMatchDialogAC_Access(matchedFields);
	}
	else if (bExtra_paved_area)
	{
		openMatchDialogEP_Extra_paved_area(matchedFields);
	}
	else if (bDownspout)
	{
		openMatchDialogDS_Downspout(matchedFields);
	}
	else if (bHorizontal_reflector_point)
	{
		openMatchDialogHP_Horizontal_reflector_point(matchedFields);
	}
	else if (bVertical_Signs)
	{
		openMatchDialogVS_Vertical_Signs(matchedFields);
	}
	else if (bIntersections)
	{
		openMatchDialogIS_Intersections(matchedFields);
	}
	else if (bLighting)
	{
		openMatchDialogLT_Lighting(matchedFields);
	}
	else if (bLinks)
	{
		openMatchDialogLK_Links(matchedFields);
	}
	else if (bOverpass)
	{
		openMatchDialogOP_Overpass(matchedFields);
	}
	else if (bRailway_crossing)
	{
		openMatchDialogRC_Railway_crossing(matchedFields);
	}
	else if (bRoundabout)
	{
		openMatchDialogRD_Roundabout(matchedFields);
	}
	else if (bRoad_marking_point)
	{
		openMatchDialogRP_Road_marking_point(matchedFields);
	}
	else if (bTraffic_calming_elements)
	{
		openMatchDialogTC_Traffic_calming_elements(matchedFields);
	}
	else if (bTraffic_lights)
	{
		openMatchDialogTL_Traffic_lights(matchedFields);
	}
	else if (bVariable_message_panel)
	{
		openMatchDialogVM_Variable_message_panel(matchedFields);
	}
	else if (bVertical_reflector)
	{
		openMatchDialogVL_Vertical_reflector(matchedFields);
	}
	else if (bMilestones)
	{
		openMatchDialogMS_Milestones(matchedFields);
	}
	else if (bSign_support)
	{
		openMatchDialogSS_Sign_support(matchedFields);
	}
}

void ccPointPickingGenericInterface::deleteMatchingRowFromCSV(const QString& fileName, const QStringList& matchedFields)
{
	QString check_file = selected_Path + "/" + fileName;
	//QString check_file =  fileName;
	QFile file(check_file);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open CSV file for reading.");
		return;
	}
	QStringList fileContent;
	QTextStream in(&file);

	// Read the file line by line
	while (!in.atEnd())
	{
		QString line = in.readLine();
		QStringList fields = line.split(";");

		if (fields.size() > 0)
		{
			// Extract the last column
			QString lastColumn = fields.last().trimmed();

			// Compare with the last matched field
			if (lastColumn != matchedFields.last().trimmed())
			{
				fileContent.append(line); // Keep non-matching lines
			}
		}
		else
		{
			fileContent.append(line); // Keep malformed or empty lines
		}
	}
	file.close();

	// Write updated content back to the file
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		ccLog::Error("Failed to open CSV file for writing.");
		return;
	}

	QTextStream out(&file);
	for (const QString& line : fileContent)
	{
		out << line << "\n";
	}
	file.close();

	ccLog::Print("Matched row deleted.");
	countRowsInCSV(fileName, Assert_Count, false, false, false);
}

void ccPointPickingGenericInterface::removePointFromTempCloud(ccPointCloud* cloud, double x, double y, double z)
{
	ccLog::Print(QString("[INFO] removePointFromTempCloud called with point (%1, %2, %3)").arg(x).arg(y).arg(z));
	ccLog::Print(QString("passed cloud (%1").arg(cloud->size()));
	ErrorFinding("temp cloud @@@@@@@@@@@@@ 1");

	try
	{
		if (!cloud)
		{
			ccLog::Error("[ERROR] Input cloud is null.");
			return;
		}
		ErrorFinding("temp cloud @@@@@@@@@@@@@ 2");
		const double tolerance = 1e-3;           // ≈ 0.001 (1 mm)
		const double toleranceSq = tolerance * tolerance;

		ccPointCloud* newCloud = new ccPointCloud();
		newCloud->setGlobalShift(scale); // assumes 'scale' is defined
		newCloud->setName(cloud->getName());

		if (!newCloud->reserve(cloud->size()))
		{
			ccLog::Error("[ERROR] Failed to reserve memory in new cloud.");
			delete newCloud;
			return;
		}

		//Handle RGB colors
		bool copyRGB = cloud->hasColors();
		if (copyRGB)
		{
			if (!newCloud->reserveTheRGBTable())
			{
				ccLog::Error("[ERROR] Failed to reserve RGB table.");
				delete newCloud;
				return;
			}
			newCloud->showColors(true);
		}

		//Handle normals
		bool copyNormals = cloud->hasNormals();
		if (copyNormals)
		{
			newCloud->reserveTheNormsTable();
			newCloud->showNormals(true);
		}

		//Scalar fields
		std::vector<CCCoreLib::ScalarField*> newScalarFields;
		for (unsigned j = 0; j < cloud->getNumberOfScalarFields(); ++j)
		{
			CCCoreLib::ScalarField* origSF = cloud->getScalarField(j);
			if (origSF)
			{
				int sfIdx = newCloud->addScalarField(origSF->getName());
				newScalarFields.push_back(sfIdx >= 0 ? newCloud->getScalarField(sfIdx) : nullptr);
			}
			else
			{
				newScalarFields.push_back(nullptr);
			}
		}

		//Copy all points except the one to remove
		for (unsigned i = 0; i < cloud->size(); ++i)
		{
			const CCVector3* pt = cloud->getPoint(i);
			double dx = pt->x - x;
			double dy = pt->y - y;
			double dz = pt->z - z;
			double distSq = dx * dx + dy * dy + dz * dz;

			if (distSq <= toleranceSq)
				continue;

			newCloud->addPoint(*pt);

			if (copyRGB)
				newCloud->addColor(cloud->getPointColor(i));

			if (copyNormals)
				newCloud->addNorm(cloud->getPointNormal(i));

			for (unsigned j = 0; j < newScalarFields.size(); ++j)
			{
				if (newScalarFields[j])
				{
					auto* origSF = cloud->getScalarField(j);
					newScalarFields[j]->addElement(origSF->getValue(i));
				}
			}
		}
		ErrorFinding("temp cloud @@@@@@@@@@@@@ 3");
		newCloud->resize(newCloud->size());
		newCloud->setPointSize(16);

		if (newCloud->size() == 0)
		{
			ccLog::Warning("[WARNING] Resulting cloud is empty. Nothing to display.");
			delete newCloud;
			return;
		}

		//Apply scalar field visualization if available
		if (cloud->getNumberOfScalarFields() > 0)
		{
			int sfIdx = cloud->getCurrentDisplayedScalarFieldIndex();
			if (sfIdx >= 0 && sfIdx < static_cast<int>(newScalarFields.size()) && newScalarFields[sfIdx])
			{
				newCloud->setCurrentScalarField(sfIdx);
				newCloud->showSF(true);
			}
		}
		ErrorFinding("temp cloud @@@@@@@@@@@@@ 4");
		newCloud->setVisible(true);
		newCloud->setEnabled(true);
		newCloud->setSelected(false);
		ErrorFinding("temp cloud @@@@@@@@@@@@@ 5");
		// Remove old from DB tree
		MainWindow::TheInstance()->removeFromDB(cloud, true);
		ErrorFinding("temp cloud @@@@@@@@@@@@@ 6");
		//Add to 3D view using only newtargetWin
		if (newtargetWin)
		{
			newtargetWin->removeFromOwnDB(cloud);
		}
		else
		{
			ccLog::Warning("[WARNING] newtargetWin is null - cannot display cloud.");
		}
		ErrorFinding("temp cloud @@@@@@@@@@@@@ 7");
		//Add to DB tree before removing old
		MainWindow::TheInstance()->addToDB(newCloud);
		ErrorFinding("temp cloud @@@@@@@@@@@@@ 8");
		if (newtargetWin)
		{
			newtargetWin->addToOwnDB(newCloud);      // add new
		}
		else
		{
			ccLog::Warning("[WARNING] newtargetWin is null - cannot display cloud.");
		}
		ErrorFinding("temp cloud @@@@@@@@@@@@@ 9");
		Temporary_cloud_data = newCloud;

		ccLog::Print(QString("passed tempory cloud (%1").arg(newCloud->size()));

		/*newtargetWin->refresh();*/
		newtargetWin->redraw();
	}
	catch (const std::exception& e)
	{
		ccLog::Error(QString("[EXCEPTION] removePointFromTempCloud: %1").arg(e.what()));
	}
	catch (...)
	{
		ccLog::Error("[EXCEPTION] Unknown error in removePointFromTempCloud.");
	}
}

void ccPointPickingGenericInterface::removePointFromOriginalCloud(ccPointCloud* cloud, double x, double y, double z)
{
	ccLog::Print(QString("[INFO] Entered removePointFromOriginalCloud with point (%1, %2, %3)").arg(x).arg(y).arg(z));
	ErrorFinding("original cloud ############ 1");
	try
	{
		// Stage 1: Initial Checks
		if (!cloud)
		{
			ccLog::Error("[ERROR] Input cloud is null");
			return;
		}
		ErrorFinding("original cloud ############ 2");
		const unsigned cloudSize = cloud->size();
		if (cloudSize == 0)
		{
			ccLog::Warning("[WARNING] Input cloud is empty");
			return;
		}

		const double tolerance = 1e-3;           // ≈ 0.001 (1 mm)
		const double toleranceSq = tolerance * tolerance;
		ErrorFinding("original cloud ############ 3");
		// Stage 2: Create new cloud
		ccPointCloud* newCloud = new ccPointCloud();
		if (!newCloud)
		{
			ccLog::Error("[ERROR] Failed to allocate memory for newCloud");
			return;
		}
		newCloud->setGlobalShift(scale); // use existing global shift if set
		newCloud->setName(cloud->getName());

		if (!newCloud->reserve(cloudSize))
		{
			ccLog::Error("[ERROR] Failed to reserve space in newCloud");
			delete newCloud;
			return;
		}

		// RGB Colors
		bool hasRGB = cloud->hasColors();
		if (hasRGB && !newCloud->reserveTheRGBTable())
		{
			ccLog::Error("[ERROR] Failed to reserve RGB table");
			delete newCloud;
			return;
		}
		newCloud->showColors(hasRGB);

		// Normals
		bool hasNormals = cloud->hasNormals();
		if (hasNormals && !newCloud->reserveTheNormsTable())
		{
			ccLog::Error("[ERROR] Failed to reserve normals");
			delete newCloud;
			return;
		}
		newCloud->showNormals(hasNormals);

		// Scalar Fields
		std::vector<CCCoreLib::ScalarField*> newScalarFields;
		for (unsigned j = 0; j < cloud->getNumberOfScalarFields(); ++j)
		{
			auto* origSF = cloud->getScalarField(j);
			if (origSF)
			{
				int sfIdx = newCloud->addScalarField(origSF->getName());
				newScalarFields.push_back(sfIdx >= 0 ? newCloud->getScalarField(sfIdx) : nullptr);
			}
			else
			{
				newScalarFields.push_back(nullptr);
			}
		}

		// Stage 3: Copying points (except the one to remove)
		for (unsigned i = 0; i < cloudSize; ++i)
		{
			const CCVector3* pt = cloud->getPoint(i);
			if (!pt) continue;

			double dx = pt->x - x;
			double dy = pt->y - y;
			double dz = pt->z - z;
			double distSq = dx * dx + dy * dy + dz * dz;

			ccLog::Print(QString("[DEBUG] Checking point #%1 - (%2, %3, %4) | distSq = %5")
				.arg(i)
				.arg(pt->x, 0, 'f', 6)
				.arg(pt->y, 0, 'f', 6)
				.arg(pt->z, 0, 'f', 6)
				.arg(distSq, 0, 'e', 12));

			if (distSq <= toleranceSq)
			{
				ccLog::Print(QString("[DEBUG] --> Point #%1 MATCHED and will be removed").arg(i));
				continue;
			}
			else
			{
				ccLog::Print(QString("[DEBUG] --> Point #%1 does NOT match").arg(i));
			}

			newCloud->addPoint(*pt);


			if (hasRGB)
				newCloud->addColor(cloud->getPointColor(i));

			if (hasNormals)
				newCloud->addNorm(cloud->getPointNormal(i));

			for (unsigned j = 0; j < newScalarFields.size(); ++j)
			{
				if (newScalarFields[j])
					newScalarFields[j]->addElement(cloud->getScalarField(j)->getValue(i));
			}
		}
		ErrorFinding("original cloud ############ 4");
		// Finalize new cloud
		newCloud->resize(newCloud->size());
		newCloud->setPointSize(16);

		// Display scalar field if applicable
		if (cloud->getNumberOfScalarFields() > 0)
		{
			int sfIdx = cloud->getCurrentDisplayedScalarFieldIndex();
			if (sfIdx >= 0 && sfIdx < static_cast<int>(newScalarFields.size()) && newScalarFields[sfIdx])
			{
				newCloud->setCurrentScalarField(sfIdx);
				newCloud->showSF(true);
			}
		}

		ccLog::Print(QString("Original point cloud size @## %1").arg(cloud->size()));
		ErrorFinding("original cloud ############ 5");
		MainWindow::TheInstance()->removeFromDB(cloud, true);
		ErrorFinding("original cloud ############ 6");
		// Stage 4: Replace cloud in DB
		if (m_associatedWin)
		{
			m_associatedWin->removeFromOwnDB(cloud);
		}
		else
		{
			ccLog::Warning("[WARNING] m_associatedWin is null - skipping view update for old cloud removal");
		}
		ErrorFinding("original cloud ############ 7");
		newCloud->setVisible(true);
		ErrorFinding("original cloud ############ 8");
		MainWindow::TheInstance()->addToDB(newCloud);
		ErrorFinding("original cloud ############ 9");
		//ccLog::Print(QString("Original point cloud size afterrrrrrrrrrrr @## %1").arg(Original_cloud_data->size()));

		ErrorFinding("original cloud ############ 10");
		// Stage 5: Display new cloud
		if (m_associatedWin)
		{
			m_associatedWin->addToOwnDB(newCloud);
		}
		else
		{
			ccLog::Warning("[WARNING] m_associatedWin is null - cannot display new cloud");
		}

		ErrorFinding("original cloud ############ 11");
		/*m_associatedWin->refresh();*/
		m_associatedWin->redraw();

		// Save references
		Original_cloud_data = newCloud;
		Reference_Original_cloud_data = newCloud;

		Original_Data_Cloud1 = true;
		ccLog::Print(QString("[INFO] Replaced cloud with new version: %1 (size: %2)").arg(newCloud->getName()).arg(newCloud->size()));
	}
	catch (const std::exception& e)
	{
		ccLog::Error(QString("[EXCEPTION] removePointFromOriginalCloud: %1").arg(e.what()));
	}
	catch (...)
	{
		ccLog::Error("[EXCEPTION] Unknown error in removePointFromOriginalCloud");
	}
}

//void ccPointPickingGenericInterface::removePointFromOriginalCloud(ccPointCloud* cloud, double x, double y, double z)
//{
//	ccLog::Print(QString("Entered removePointFromOriginalCloud with point (%1, %2, %3)").arg(x).arg(y).arg(z));
//	ErrorFinding("Stage 1: Initial check");
//
//	try
//	{
//		if (!cloud)
//		{
//			ccLog::Error("Input cloud is null");
//			return;
//		}
//
//		const unsigned cloudSize = cloud->size();
//		if (cloudSize == 0)
//		{
//			ccLog::Warning("Input cloud is empty");
//			return;
//		}
//
//		const double toleranceSq = 1e-12; // Square of 1e-6
//
//		// Create a new cloud to hold the remaining points
//		ccPointCloud* newCloud = new ccPointCloud();
//		if (!newCloud)
//		{
//			ccLog::Error("Failed to allocate memory for newCloud");
//			return;
//		}
//
//		newCloud->setGlobalShift(scale); // Assuming scale is properly set
//		if (!newCloud->reserve(cloudSize))
//		{
//			ccLog::Error("Failed to reserve space in newCloud");
//			delete newCloud;
//			return;
//		}
//
//		// Handle color table
//		if (cloud->hasColors())
//		{
//			if (!newCloud->reserveTheRGBTable())
//			{
//				ccLog::Error("Failed to reserve RGB table in newCloud");
//				delete newCloud;
//				return;
//			}
//			newCloud->showColors(true);
//		}
//
//		// Handle normals
//		if (cloud->hasNormals())
//		{
//			if (!newCloud->reserveTheNormsTable())
//			{
//				ccLog::Error("Failed to reserve normals in newCloud");
//				delete newCloud;
//				return;
//			}
//			newCloud->showNormals(true);
//		}
//
//		// Copy scalar fields
//		std::vector<CCCoreLib::ScalarField*> newScalarFields;
//		for (unsigned j = 0; j < cloud->getNumberOfScalarFields(); ++j)
//		{
//			CCCoreLib::ScalarField* origSF = cloud->getScalarField(j);
//			if (origSF)
//			{
//				int sfIdx = newCloud->addScalarField(origSF->getName());
//				newScalarFields.push_back(sfIdx >= 0 ? newCloud->getScalarField(sfIdx) : nullptr);
//			}
//			else
//			{
//				newScalarFields.push_back(nullptr);
//			}
//		}
//
//		ErrorFinding("Stage 2: Starting point filtering");
//
//		// Copy all points except the one to remove
//		for (unsigned i = 0; i < cloudSize; ++i)
//		{
//			const CCVector3* pt = cloud->getPoint(i);
//			if (!pt) continue;
//
//			double distSq = (pt->x - x) * (pt->x - x) + (pt->y - y) * (pt->y - y) + (pt->z - z) * (pt->z - z);
//			if (distSq <= toleranceSq)
//				continue; // skip the point to be removed
//
//			newCloud->addPoint(*pt);
//
//			if (cloud->hasColors())
//				newCloud->addColor(cloud->getPointColor(i));
//
//			if (cloud->hasNormals())
//				newCloud->addNorm(cloud->getPointNormal(i));
//
//			for (unsigned j = 0; j < newScalarFields.size(); ++j)
//			{
//				if (newScalarFields[j])
//				{
//					CCCoreLib::ScalarField* origSF = cloud->getScalarField(j);
//					newScalarFields[j]->addElement(origSF->getValue(i));
//				}
//			}
//		}
//
//		ErrorFinding("Stage 3: Finalizing new cloud");
//
//		newCloud->setName(cloud->getName());
//		newCloud->resize(newCloud->size());
//
//		if (cloud->getNumberOfScalarFields() > 0)
//		{
//			int sfIdx = cloud->getCurrentDisplayedScalarFieldIndex();
//			if (sfIdx >= 0 && sfIdx < static_cast<int>(newScalarFields.size()) && newScalarFields[sfIdx])
//			{
//				newCloud->setCurrentScalarField(sfIdx);
//				newCloud->showSF(true);
//			}
//		}
//
//		ErrorFinding("Stage 4: Removing old cloud");
//
//		// Add the new cloud to the DB and window first
//		MainWindow::TheInstance()->addToDB(newCloud);
//
//		if (m_associatedWin)
//		{
//			m_associatedWin->addToOwnDB(newCloud);
//		}
//
//		// Now it's safe to remove the old cloud
//		MainWindow::TheInstance()->removeFromDB(cloud);
//
//		// Update references
//		Original_cloud_data = newCloud;
//		Reference_Original_cloud_data = newCloud;
//
//		// Redraw after all operations are complete
//		if (m_associatedWin)
//		{
//			m_associatedWin->redraw();
//		}
//
//		// Update references
//		Original_cloud_data = newCloud;
//		Reference_Original_cloud_data = newCloud;
//
//		ccLog::Print(QString("[INFO] New cloud created: %1, size: %2").arg(newCloud->getName()).arg(newCloud->size()));
//
//		// Add to window if available
//		if (m_associatedWin)
//		{
//			m_associatedWin->addToOwnDB(newCloud);
//			m_associatedWin->redraw();
//			ErrorFinding("Stage 6: Redraw complete");
//		}
//		else
//		{
//			ccLog::Warning("m_associatedWin is null, skipping redraw");
//		}
//	}
//	catch (const std::exception& e)
//	{
//		ccLog::Error(QString("Standard exception in removePointFromOriginalCloud: %1").arg(e.what()));
//	}
//	catch (...)
//	{
//		ccLog::Error("Unknown exception in removePointFromOriginalCloud.");
//	}
//}




//void ccPointPickingGenericInterface::removePointFromOriginalCloud(ccPointCloud* cloud, double x, double y, double z)
//{
//	ccLog::Print(QString("Entered removePointFromTempCloud with point (%1, %2, %3)").arg(x).arg(y).arg(z));
//	ErrorFinding("entered into $ removePointFromOriginalCloud 1");
//	try
//	{
//		if (!cloud)
//		{
//			ccLog::Error("Input cloud is null");
//			return;
//		}
//		ErrorFinding("entered into $ removePointFromOriginalCloud 2");
//		const double tolerance = 1e-6;
//		ErrorFinding("entered into $ removePointFromOriginalCloud 3");
//		newCloud = new ccPointCloud();
//		newCloud->setGlobalShift(scale); // Assumes 'scale' is defined elsewhere
//		ErrorFinding("entered into $ removePointFromOriginalCloud 4");
//		newCloud->reserve(cloud->size());
//		ErrorFinding("entered into $ removePointFromOriginalCloud 5");
//		if (cloud->hasColors())
//		{
//			newCloud->reserveTheRGBTable();
//			newCloud->showColors(true);
//		}
//		ErrorFinding("entered into $ removePointFromOriginalCloud 6");
//		if (cloud->hasNormals())
//		{
//			newCloud->reserveTheNormsTable();
//			newCloud->showNormals(true);
//		}
//		ErrorFinding("entered into $ removePointFromOriginalCloud 7");
//		// Clone scalar fields
//		std::vector<CCCoreLib::ScalarField*> newScalarFields;
//		for (unsigned j = 0; j < cloud->getNumberOfScalarFields(); ++j)
//		{
//			CCCoreLib::ScalarField* origSF = cloud->getScalarField(j);
//			if (origSF)
//			{
//				int sfIdx = newCloud->addScalarField(origSF->getName());
//				if (sfIdx >= 0)
//					newScalarFields.push_back(newCloud->getScalarField(sfIdx));
//				else
//					newScalarFields.push_back(nullptr);
//			}
//			else
//			{
//				newScalarFields.push_back(nullptr);
//			}
//		}
//		ErrorFinding("entered into $ removePointFromOriginalCloud 8");
//		// Copy all points except the one to be removed
//		for (unsigned i = 0; i < cloud->size(); ++i)
//		{
//			CCVector3 currentPoint = *cloud->getPoint(i);
//
//			double distSq =
//				(currentPoint.x - x) * (currentPoint.x - x) +
//				(currentPoint.y - y) * (currentPoint.y - y) +
//				(currentPoint.z - z) * (currentPoint.z - z);
//
//			if (distSq <= tolerance * tolerance)
//				continue;
//
//			newCloud->addPoint(currentPoint);
//
//			if (cloud->hasColors())
//			{
//				const ccColor::Rgb& color = cloud->getPointColor(i);
//				newCloud->addColor(color);
//				newCloud->setPointSize(16);
//			}
//
//			if (cloud->hasNormals())
//			{
//				const CCVector3& normal = cloud->getPointNormal(i);
//				newCloud->addNorm(normal);
//			}
//
//			for (unsigned j = 0; j < newScalarFields.size(); ++j)
//			{
//				if (newScalarFields[j])
//				{
//					CCCoreLib::ScalarField* origSF = cloud->getScalarField(j);
//					newScalarFields[j]->addElement(origSF->getValue(i));
//				}
//			}
//		}
//		ErrorFinding("entered into $ removePointFromOriginalCloud 9");
//		newCloud->setName(cloud->getName());
//		newCloud->resize(newCloud->size());
//		ErrorFinding("entered into $ removePointFromOriginalCloud 10");
//		if (cloud->getNumberOfScalarFields() > 0)
//		{
//			int sfIdx = cloud->getCurrentDisplayedScalarFieldIndex();
//			if (sfIdx >= 0 && sfIdx < static_cast<int>(newScalarFields.size()) && newScalarFields[sfIdx])
//			{
//				newCloud->setCurrentScalarField(sfIdx);
//				newCloud->showSF(true);
//			}
//		}
//		ErrorFinding("entered into $ removePointFromOriginalCloud 11");
//		// Remove old cloud from DB and window
//		/*if (m_associatedWin)
//		{
//			ErrorFinding("entered into $ removePointFromOriginalCloud 12");
//			m_associatedWin->removeFromOwnDB(cloud);
//			ErrorFinding("entered into $ removePointFromOriginalCloud 13");
//		}
//		else
//		{
//			ccLog::Warning("newtargetWin is null - skipping removeFromOwnDB");
//		}*/
//
//		MainWindow::TheInstance()->removeFromDB(cloud);
//		ErrorFinding("entered into $ removePointFromOriginalCloud 14");
//		// Add new cloud to DB and display
//		MainWindow::TheInstance()->addToDB(newCloud);
//		Original_cloud_data = newCloud;
//		Reference_Original_cloud_data = newCloud;
//		ccLog::Print(QString("[after] cloud is present: %1, size %2").arg(Reference_Original_cloud_data->getName()).arg(Reference_Original_cloud_data->size()));
//		ErrorFinding("entered into $ removePointFromOriginalCloud 15");
//		if (m_associatedWin)
//		{
//			m_associatedWin->addToOwnDB(newCloud);
//			m_associatedWin->redraw();
//			ErrorFinding("entered into $ removePointFromOriginalCloud 16");
//		}
//		else
//		{
//			ccLog::Print("m_associatedWin is null - cannot add or redraw new cloud");
//		}
//	}
//	catch (const std::exception& e)
//	{
//		ccLog::Error(QString("Standard exception caught in removePointFromTempCloud: %1").arg(e.what()));
//	}
//	catch (...)
//	{
//		ccLog::Error("Unknown exception caught in removePointFromTempCloud.");
//	}
//}

const double PI = 3.14159265358979323846;
const double a = 6378137.0;  // WGS 84 Major axis
const double b = 6356752.314; // WGS 84 Minor axis
const double f = 0.003352811; // WGS 84 flattening
const double k0 = 0.9996;     // Scale on central meridian
const double MPI = 3.14159265358979323846;
const double drad = MPI / 180.0;


double ccPointPickingGenericInterface::UTMToLongitude(double utmZ, double utmX, double utmY) const
{
	double longitude = 0.0;

	double e = sqrt(1.0 - (b / a) * (b / a));
	double e0 = e / sqrt(1.0 - e * e);
	double esq = (1.0 - (b / a) * (b / a));
	double e0sq = e * e / (1.0 - e * e);
	double zcm = 3.0 + 6.0 * (utmZ - 1.0) - 180.0;  // Central meridian
	double e1 = (1.0 - sqrt(1.0 - e * e)) / (1.0 + sqrt(1.0 - e * e)); // e1

	// Arc length along standard meridian
	double M = utmY / k0;  // Change from y to utmY
	double mu = M / (a * (1.0 - esq * (1.0 / 4.0 + esq * (3.0 / 64.0 + 5.0 * esq / 256.0))));

	double phi1 = mu + e1 * (3.0 / 2.0 - 27.0 * e1 * e1 / 32.0) * sin(2.0 * mu) +
		e1 * e1 * (21.0 / 16.0 - 55.0 * e1 * e1 / 32.0) * sin(4.0 * mu) +
		e1 * e1 * e1 * (sin(6.0 * mu) * 151.0 / 96.0 + e1 * sin(8.0 * mu) * 1097.0 / 512.0);

	double C1 = e0sq * pow(cos(phi1), 2.0);
	double T1 = pow(tan(phi1), 2.0);
	double N1 = a / sqrt(1.0 - pow(e * sin(phi1), 2.0));
	double R1 = N1 * (1.0 - e * e) / (1.0 - pow(e * sin(phi1), 2.0));
	double D = (utmX - 500000.0) / (N1 * k0);  // Change from x to utmX

	double lng = D * (1.0 + D * D * ((-1.0 - 2.0 * T1 - C1) / 6.0 + D * D *
		(5.0 - 2.0 * C1 + 28.0 * T1 - 3.0 * C1 * C1 + 8.0 * e0sq + 24.0 * T1 * T1) / 120)) / cos(phi1);
	double lngd = zcm + lng / drad;

	longitude = floor(1000000.0 * lngd) / 1000000.0;

	return longitude;
}

double ccPointPickingGenericInterface::UTMToLatitude(double utmZ, double utmX, double utmY) const
{
	double latitude = 0.0;

	double e = sqrt(1.0 - pow(b / a, 2));
	double e0 = e / sqrt(1.0 - pow(e, 2));
	double esq = (1.0 - pow(b / a, 2));
	double e0sq = e * e / (1.0 - e * e);
	double zcm = 3.0 + 6.0 * (utmZ - 1.0) - 180.0;
	double e1 = (1.0 - sqrt(1.0 - e * e)) / (1.0 + sqrt(1.0 - e * e));

	double M = utmY / k0;  // Change from y to utmY
	double mu = M / (a * (1.0 - esq * (1.0 / 4.0 + esq * (3.0 / 64.0 + 5.0 * esq / 256.0))));

	double phi1 = mu + e1 * (3.0 / 2.0 - 27.0 * e1 * e1 / 32.0) * sin(2.0 * mu) +
		e1 * e1 * (21.0 / 16.0 - 55.0 * e1 * e1 / 32.0) * sin(4.0 * mu) +
		e1 * e1 * e1 * (sin(6.0 * mu) * 151.0 / 96.0 + e1 * sin(8.0 * mu) * 1097.0 / 512.0);

	double C1 = e0sq * pow(cos(phi1), 2.0);
	double T1 = pow(tan(phi1), 2.0);
	double N1 = a / sqrt(1.0 - pow(e * sin(phi1), 2.0));
	double R1 = N1 * (1.0 - e * e) / (1.0 - pow(e * sin(phi1), 2.0));
	double D = (utmX - 500000.0) / (N1 * k0);  // Change from x to utmX

	double phi = (D * D) * (1.0 / 2.0 - D * D * (5.0 + 3.0 * T1 + 10.0 * C1 - 4.0 * C1 * C1 - 9.0 * e0sq) / 24.0);
	phi += pow(D, 6.0) * (61.0 + 90.0 * T1 + 298.0 * C1 + 45.0 * T1 * T1 - 252.0 * e0sq - 3.0 * C1 * C1) / 720.0;
	phi = phi1 - (N1 * tan(phi1) / R1) * phi;

	latitude = floor(1000000.0 * phi / drad) / 1000000.0;

	return latitude;
}

void ccPointPickingGenericInterface::createPolyline(const CCVector3& point1, const CCVector3& point2)
{
	ccLog::Print("creating polyline using the 2 given points ---");

	ErrorFinding("Creating the reference polyline for distance finding # 1");
	// Create a point cloud for the polyline vertices
	ccPointCloud* vertices = new ccPointCloud("Vertices");
	vertices->reserve(2); // Reserve space for two points

	// Add the points to the point cloud
	vertices->addPoint(point1);
	vertices->addPoint(point2);

	// Create the polyline
	ccPolyline* polyline = new ccPolyline(vertices);
	polyline->addChild(vertices); // Attach the point cloud as a child
	polyline->reserve(2); // Reserve space for two vertices

	// Define the indices of the vertices forming the polyline
	polyline->addPointIndex(0);
	polyline->addPointIndex(1);

	// Set properties for the polyline
	polyline->setColor(ccColor::red); // Set the polyline color (red in this case)
	polyline->showColors(true); // Enable color visualization
	polyline->showVertices(true);
	polyline->setVertexMarkerWidth(10);
	polyline->setWidth(2); // Set polyline width
	polyline->setName("Sample Polyline");

	// Finalize the polyline
	polyline->setVisible(true);
	polyline->setEnabled(true);

	//MainWindow::TheInstance()->addToDB(polyline, false, true, false, false);
	ErrorFinding("Creating the reference polyline for distance finding # 2");
	if (newtargetWin)
	{
		newtargetWin->addToOwnDB(polyline);
		Stored_polyline = polyline;
		newtargetWin->redraw();
	}
	else
	{
		delete polyline; // Clean up if the polyline cannot be added to the scene
	}

	ErrorFinding("Creating the reference polyline for distance finding # 3");
}

void ccPointPickingGenericInterface::collectLasEntities()
{
	// 1) Find the CC window #1
	ccGLWindowInterface* win1 = nullptr;
	MainWindow* mw = MainWindow::TheInstance();
	std::vector<ccGLWindowInterface*> glWins;
	mw->GetGLWindows(glWins);
	for (auto* w : glWins)
		if (w && w->getUniqueID() == 1)
		{
			win1 = w;
			break;
		}
	if (!win1)
	{
		ccLog::Warning("[DEBUG] No active window with unique ID 1 found.");
		return;
	}

	// 2) Get its scene DB root
	ccHObject* dbRoot = win1->getSceneDB();
	if (!dbRoot)
	{
		ccLog::Warning("[DEBUG] No scene database found for window #1.");
		return;
	}

	// 3) Clear previous results
	m_toSegment.clear();
	bool foundVisibleLas = false;

	// ------------------------------------------------------------------------
	// 4) Helper A: find the first visible .las file
	// ------------------------------------------------------------------------
	std::function<void(ccHObject*)> findVisibleLas = [&](ccHObject* parent)
		{
			if (foundVisibleLas)
				return;

			for (unsigned i = 0; i < parent->getChildrenNumber(); ++i)
			{
				ccHObject* child = parent->getChild(i);
				if (!child) continue;

				QString name = child->getName();
				if (name.endsWith(".las", Qt::CaseInsensitive) && child->isEnabled())
				{
					ccLog::Print(QString("[DEBUG] Found visible .las cloud: %1").arg(name));
					m_toSegment.insert(child);
					foundVisibleLas = true;
					return;
				}

				findVisibleLas(child);
				if (foundVisibleLas)
					return;
			}
		};
	findVisibleLas(dbRoot);

	// ------------------------------------------------------------------------
	// 5) If no .las found, merge all visible sub‐clouds under ".las classes"
	// ------------------------------------------------------------------------
	if (!foundVisibleLas)
	{
		ccLog::Print("[DEBUG] No visible .las found. Merging visible clouds under '.las classes'...");

		// 5a) Gather pointers to all visible sub‐clouds
		std::vector<ccPointCloud*> visibleClouds;
		std::function<void(ccHObject*)> gatherClasses = [&](ccHObject* parent)
			{
				for (unsigned i = 0; i < parent->getChildrenNumber(); ++i)
				{
					ccHObject* child = parent->getChild(i);
					if (!child) continue;

					QString name = child->getName();
					if (name.endsWith(".las classes", Qt::CaseInsensitive))
					{
						ccLog::Print(QString("[DEBUG] Found '.las classes' group: %1").arg(name));
						for (unsigned j = 0; j < child->getChildrenNumber(); ++j)
						{
							ccHObject* sub = child->getChild(j);
							if (!sub || !sub->isEnabled()) continue;

							ccPointCloud* pc = ccHObjectCaster::ToPointCloud(sub);
							if (pc)
							{
								ccLog::Print(QString(" └─ [DEBUG] Adding to merge list: %1").arg(pc->getName()));
								visibleClouds.push_back(pc);
							}
							else
							{
								ccLog::Print(QString(" └─ [DEBUG] Skipped (not a point cloud): %1").arg(sub->getName()));
							}
						}
					}

					gatherClasses(child);
				}
			};
		gatherClasses(dbRoot);

		if (visibleClouds.empty())
		{
			ccLog::Warning("[DEBUG] No visible class clouds found to merge.");
		}
		else
		{
			// 5b) Create a merged cloud
			ccPointCloud* merged = new ccPointCloud("MergedClassesCloud");
			// Reserve total points
			size_t totalPts = 0;
			for (auto* pc : visibleClouds)
				totalPts += pc->size();
			merged->reserve(static_cast<unsigned>(totalPts));

			// Copy points (and colors if present)
			bool needColors = false;
			for (auto* pc : visibleClouds)
				if (pc->hasColors()) { needColors = true; break; }
			if (needColors)
				merged->reserveTheRGBTable();

			for (auto* pc : visibleClouds)
			{
				copyGlobalShiftAndScalarFields(pc, merged);

				for (unsigned k = 0; k < pc->size(); ++k)
				{
					merged->addPoint(*pc->getPoint(k));
					copyPointAttributes(pc, merged, k);
					if (needColors)
						merged->addColor(pc->getPointColor(k));
				}

				handleScalarFieldActivation(pc, merged);
			}

			ccLog::Print(QString("[DEBUG] Merged %1 clouds into '%2' with %3 points")
				.arg(visibleClouds.size())
				.arg(merged->getName())
				.arg(merged->size()));

			m_toSegment.insert(merged);
		}
	}

	// ------------------------------------------------------------------------
	// 6) Final summary
	// ------------------------------------------------------------------------
	if (m_toSegment.isEmpty())
	{
		ccLog::Warning("[DEBUG] No valid LAS or merged class cloud in m_toSegment.");
	}
	else
	{
		ccLog::Print(QString("[DEBUG] m_toSegment contains %1 cloud(s):")
			.arg(m_toSegment.size()));
		for (ccHObject* e : m_toSegment)
			ccLog::Print(QString("   → %1").arg(e->getName()));
	}
}

void ccPointPickingGenericInterface::processLasEntity(ccHObject* entity, const CCVector3& minCorner, const CCVector3& maxCorner)
{
	ccGenericPointCloud* cloud = ccHObjectCaster::ToGenericPointCloud(entity);
	if (!cloud)
	{
		ccLog::Warning(QString("Entity '%1' is not a valid point cloud. Skipping.").arg(entity->getName()));
		return;
	}

	ccLog::Print(QString("Processing cloud '%1'...").arg(cloud->getName()));
	ccPointCloud* newCloud = createFilteredPointCloud(cloud, minCorner, maxCorner);

	if (newCloud && newCloud->size() > 0)
	{
		finalizeNewCloud(newCloud, cloud);
	}
}

ccPointCloud* ccPointPickingGenericInterface::createFilteredPointCloud(ccGenericPointCloud* cloud, const CCVector3& minCorner, const CCVector3& maxCorner)
{
	ccPointCloud* newCloud = new ccPointCloud(cloud->getName() + "_in_bbox");
	if (!newCloud)
	{
		ccLog::Error("Failed to create a new point cloud.");
		return nullptr;
	}

	copyGlobalShiftAndScalarFields(cloud, newCloud);

	for (unsigned i = 0; i < cloud->size(); ++i)
	{
		const CCVector3* point = cloud->getPoint(i);
		if (point->x >= minCorner.x && point->x <= maxCorner.x &&
			point->y >= minCorner.y && point->y <= maxCorner.y &&
			point->z >= minCorner.z && point->z <= maxCorner.z)
		{
			newCloud->addPoint(*point);
			copyPointAttributes(cloud, newCloud, i);
		}
	}

	handleScalarFieldActivation(cloud, newCloud);

	return newCloud;
}

void ccPointPickingGenericInterface::handleScalarFieldActivation(ccGenericPointCloud* cloud, ccPointCloud* newCloud)
{
	if (!cloud || !newCloud)
	{
		ccLog::Error("Invalid cloud pointers passed to handleScalarFieldActivation.");
		return;
	}

	// Get the current active scalar field index from the original cloud
	ccPointCloud* originalCloud = ccHObjectCaster::ToPointCloud(cloud);
	if (!originalCloud)
	{
		ccLog::Error("Failed to cast original cloud to ccPointCloud.");
		return;
	}

	int activeSFIdx = originalCloud->getCurrentDisplayedScalarFieldIndex();

	// If valid, set the same scalar field as active in the new cloud
	if (activeSFIdx >= 0 && activeSFIdx < originalCloud->getNumberOfScalarFields())
	{
		std::string activeSFNameStr = originalCloud->getScalarFieldName(activeSFIdx);
		const char* activeSFName = activeSFNameStr.c_str();

		int matchingSFIdx = newCloud->getScalarFieldIndexByName(activeSFName);

		if (matchingSFIdx >= 0)
		{
			newCloud->showSF(true);
			newCloud->setCurrentDisplayedScalarField(matchingSFIdx);
			ccLog::Print(QString("[INFO] Applied active scalar field '%1' to new cloud.").arg(activeSFName));
		}
		else
		{
			ccLog::Warning(QString("New cloud does not have scalar field '%1'.").arg(activeSFName));
			newCloud->setCurrentDisplayedScalarField(-1); // fallback: no active scalar field
			newCloud->showSF(false);
		}
	}
	else
	{
		ccLog::Warning("Original cloud has no active scalar field.");
		newCloud->setCurrentDisplayedScalarField(-1);
		newCloud->showSF(false);
	}

	// Recompute min and max for all scalar fields
	for (int sfIdx = 0; sfIdx < newCloud->getNumberOfScalarFields(); ++sfIdx)
	{
		CCCoreLib::ScalarField* sf = newCloud->getScalarField(sfIdx);
		if (sf)
			sf->computeMinAndMax();
	}
}

void ccPointPickingGenericInterface::copyGlobalShiftAndScalarFields(ccGenericPointCloud* sourceCloud, ccPointCloud* targetCloud)
{
	if (!sourceCloud || !targetCloud)
	{
		ccLog::Warning("Invalid source or target cloud.");
		return;
	}

	// Copy global shift and scale
	if (sourceCloud->isShifted())
	{
		targetCloud->setGlobalShift(sourceCloud->getGlobalShift());
		targetCloud->setGlobalScale(sourceCloud->getGlobalScale());
	}

	ccPointCloud* sourcePointCloud = ccHObjectCaster::ToPointCloud(sourceCloud);
	if (sourcePointCloud)
	{
		for (int sfIdx = 0; sfIdx < sourcePointCloud->getNumberOfScalarFields(); ++sfIdx)
		{
			CCCoreLib::ScalarField* originalSF = sourcePointCloud->getScalarField(sfIdx);
			if (originalSF)
			{
				targetCloud->addScalarField(originalSF->getName());
			}
		}
	}
}

void ccPointPickingGenericInterface::copyPointAttributes(ccGenericPointCloud* sourceCloud, ccPointCloud* targetCloud, unsigned pointIndex)
{
	ccPointCloud* sourcePointCloud = ccHObjectCaster::ToPointCloud(sourceCloud);
	if (sourcePointCloud)
	{
		for (int sfIdx = 0; sfIdx < sourcePointCloud->getNumberOfScalarFields(); ++sfIdx)
		{
			CCCoreLib::ScalarField* originalSF = sourcePointCloud->getScalarField(sfIdx);
			if (originalSF)
			{
				ScalarType value = originalSF->getValue(pointIndex);
				targetCloud->getScalarField(sfIdx)->addElement(value);
				targetCloud->showSF(true);
			}
		}
	}

	if (sourceCloud->hasColors())
	{
		const ccColor::Rgba color = sourceCloud->getPointColor(pointIndex);
		targetCloud->reserveTheRGBTable();
		targetCloud->addColor(ccColor::Rgb(color.r, color.g, color.b));
	}
}

void ccPointPickingGenericInterface::finalizeNewCloud(ccPointCloud* newCloud, ccGenericPointCloud* originalCloud)
{
	static int segmentedCloudCounter = 1;
	newCloud->setName(originalCloud->getName() + QString(".%1part").arg(segmentedCloudCounter));
	segmentedCloudCounter++;

	//MainWindow::TheInstance()->addToDB(newCloud, false, true, false, false);
	setupNewCloudDisplay(newCloud);
}

void ccPointPickingGenericInterface::setupNewCloudDisplay(ccPointCloud* cloud)
{
	static int segmentedCloudCounter = 1;
	ccGenericPointCloud* deleted_cloud = nullptr;

	if (!cloud || cloud->size() == 0)
	{
		// Clean up if empty or null
		delete cloud;
		return;
	}

	ErrorFinding("EXPORT POINTS INSIDE THE CLOUD 12");

	// Name the cloud
	cloud->setName(cloud->getName() + QString(".%1part").arg(segmentedCloudCounter));

	segmentedCloudCounter++;

	// Add cloud to DB
	MainWindow* mainWindow = MainWindow::TheInstance();
	if (!mainWindow)
	{
		ccLog::Error("MainWindow instance is null. Cannot proceed.");
		delete cloud;
		return;
	}

	MainWindow::TheInstance()->addToDB(cloud, false, true, false, false);
	cloud->setEnabled(true);

	std::vector<ccGLWindowInterface*> glWindows;
	mainWindow->GetGLWindows(glWindows);

	for (ccGLWindowInterface* win : glWindows)
	{
		if (win)
		{
			ccLog::Print(QString("Active window ID: %1").arg(win->getUniqueID()));
		}
	}

	ErrorFinding("EXPORT POINTS INSIDE THE CLOUD 13");
	ccGLWindow* targetWin = nullptr;

	// Find window with unique ID 3
	for (ccGLWindowInterface* win : glWindows)
	{
		if (win && win->getUniqueID() == 3)
		{
			targetWin = dynamic_cast<ccGLWindow*>(win);

			if (targetWin)
			{
				ErrorFinding("EXPORT POINTS INSIDE THE CLOUD 14");
				ccLog::Print("Found 3D view with unique ID 3");

				ccHObject* root = targetWin->getOwnDB();
				if (root)
				{
					std::vector<ccHObject*> childrenToDelete;
					for (unsigned i = 0; i < root->getChildrenNumber(); ++i)
					{
						ccHObject* child = root->getChild(i);
						if (child)
						{
							childrenToDelete.push_back(child);
						}
					}

					// Safely remove and delete children
					for (ccHObject* child : childrenToDelete)
					{
						MainWindow::TheInstance()->removeFromDB(child);
						//if (child)
						//{
						//	// Check if the child is a ccPointCloud
						//	ccPointCloud* pc = dynamic_cast<ccPointCloud*>(child);
						//	if (pc)
						//	{
						//		// Only delete if it has more than 500 points
						//		if (pc->size() > 500)
						//		{
						//			root->removeChild(pc);
						//			delete pc;
						//			ccLog::Warning("the cloud contains more points than 500");
						//		}
						//	}
						//	else
						//	{
						//		// If not a point cloud, delete as usual
						//		root->removeChild(child);
						//		delete child;
						//	}
						//}
					}
					ErrorFinding("EXPORT POINTS INSIDE THE CLOUD 15");
				}

				targetWin->addToOwnDB(cloud, true);
				targetWin->zoomGlobal();
				targetWin->refresh();
				targetWin->redraw();
				ErrorFinding("EXPORT POINTS INSIDE THE CLOUD 16");

				// This method must also be crash-safe
				CreateSpherefromSavedCsvFile();

				ErrorFinding("EXPORT POINTS INSIDE THE CLOUD 17");
				targetWin->redraw();

				// Show the widget if applicable
				QWidget* viewWidget = dynamic_cast<QWidget*>(targetWin);
				if (viewWidget)
				{
					viewWidget->show();
				}
			}
			break; // Exit loop once found
		}
	}

	// If targetWin not found
	if (!targetWin)
	{
		ccLog::Warning("3D view with unique ID 3 not found. Cloud was added to DB but not visualized.");
	}
}
