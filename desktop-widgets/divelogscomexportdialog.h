// SPDX-License-Identifier: GPL-2.0
#ifndef DIVELOGSCOMEXPORTDIALOG_H
#define DIVELOGSCOMEXPORTDIALOG_H

#include <QDialog>
#include <QNetworkReply>
#include <QNetworkAccessManager>

#define DIVELOGSCOM_WEBSITE "divelogs.com"
#define DIVELOGSCOM_BASE_URI "https://www." DIVELOGSCOM_WEBSITE "/divelog"

namespace Ui {
class DiveLogsComExportDialog;
}

class DiveLogsComExportDialog : public QDialog
{
	Q_OBJECT
public:
	explicit DiveLogsComExportDialog(QWidget *parent = 0);
	~DiveLogsComExportDialog();
	static DiveLogsComExportDialog *instance();
	void prepareDivesForUpload(bool);
private:
	Ui::DiveLogsComExportDialog *ui;
	bool exportSelected;
	bool initialised;
private
slots:
	void checkUserID();
	void checkUserIDFinished(bool success, const QString &text);
	void UIDFromBrowser();
	void uploadFinished(bool success, const QString &text);
	void updateProgress(qreal current, qreal total);
	void uploadStatus(const QString &text);
	void doUpload();
};

#endif // DIVELOGSCOMEXPORTDIALOG_H
