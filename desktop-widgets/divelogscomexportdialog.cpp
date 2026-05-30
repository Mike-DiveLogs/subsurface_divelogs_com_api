// SPDX-License-Identifier: GPL-2.0
#include "desktop-widgets/divelogscomexportdialog.h"
#include "ui_divelogscomexportdialog.h"
#include "desktop-widgets/mainwindow.h"
#include "core/save-html.h"
#include "desktop-widgets/subsurfacewebservices.h"
#include "core/qthelper.h"
#include "core/cloudstorage.h"
#include "core/uploadDiveLogsCom.h"
#include "core/settings/qPrefCloudStorage.h"

#include <QDesktopServices>


DiveLogsComExportDialog::DiveLogsComExportDialog(QWidget *parent) :
	QDialog(parent),
	ui(new Ui::DiveLogsComExportDialog),
	exportSelected(false)
{
	ui->setupUi(this);
	initialised = false;
	// creating this connection in the .ui file appears to fail with Qt6
	connect(ui->getUIDbutton, &QPushButton::clicked, this, &DiveLogsComExportDialog::UIDFromBrowser);
	connect(ui->txtUID, &QLineEdit::textChanged, this, &DiveLogsComExportDialog::checkUserID);
}

DiveLogsComExportDialog::~DiveLogsComExportDialog()
{
	delete ui;
}

void DiveLogsComExportDialog::UIDFromBrowser()
{
	QDesktopServices::openUrl(QUrl(DIVELOGSCOM_BASE_URI "/userid"));
}

DiveLogsComExportDialog *DiveLogsComExportDialog::instance()
{
	static DiveLogsComExportDialog *self = new DiveLogsComExportDialog(MainWindow::instance());
	self->ui->txtConfigure->setHtml("");
	self->ui->txtResult->setHtml("");
	self->ui->buttonBox->setStandardButtons(QDialogButtonBox::Cancel);
	return self;
}

void DiveLogsComExportDialog::prepareDivesForUpload(bool selected)
{
	exportSelected = selected;
	ui->frameConfigure->setVisible(true);
	ui->frameResults->setVisible(false);
	ui->doUploadButton->setEnabled(false);

	ui->txtUID->setText(qPrefCloudStorage::divelogscom_uid());

	show();

	QString uid = ui->txtUID->text();

	if (!uid.isEmpty()) {
		checkUserID();
	}

}

void DiveLogsComExportDialog::checkUserID()
{

	QString uid = ui->txtUID->text();

	ui->doUploadButton->setEnabled(false);
	ui->txtConfigure->clear();

	if (uid.isEmpty() || uid.length() != 24) {
		ui->txtConfigure->setText("Please enter a valid User ID in the box above.");
	} else {
		ui->txtConfigure->setText("Checking User ID at divelogs.com...");
		connect(uploadDiveLogsCom::instance(), SIGNAL(checkUserIDFinish(bool, const QString &)),
				this, SLOT(checkUserIDFinished(bool, const QString &)));
		uploadDiveLogsCom::instance()->checkUserID(uid);
	}

}

void DiveLogsComExportDialog::checkUserIDFinished(bool success, const QString &text)
{
	if (success) {
		ui->doUploadButton->setEnabled(true);
	}
	ui->txtConfigure->setText(text);
	if (exportSelected) {
		ui->txtConfigure->append("<br><em>Trip data is only exported when \"All Dives\" is selected in the previous window.</em>");
	}
}

static QByteArray generate_html_list(const QByteArray &data)
{
	QList<QByteArray> dives = data.split('\n');
	QByteArray html;
	html.append("<html><body><table>");
	for (int i = 0; i < dives.length(); i++ ) {
		html.append("<tr>");
		QList<QByteArray> dive_details = dives[i].split(',');
		if (dive_details.length() < 3)
			continue;

		QByteArray dive_id = dive_details[0];
		QByteArray dive_delete = dive_details[1];

		html.append("<td>");
		//html.append("<a href=\"" DIVESHARE_BASE_URI "/dive/" + dive_id + "\">");

		//Title gets separated too, this puts it back together
		const char *sep = "";
		for (int t = 2; t < dive_details.length(); t++) {
			html.append(sep);
			html.append(dive_details[t]);
			sep = ",";
		}

		html.append("</a>");
		html.append("</td>");
		html.append("<td>");
		//html.append("<a href=\"" DIVESHARE_BASE_URI "/delete/dive/" + dive_delete + "\">Delete dive</a>");
		html.append("</td>"  );

		html.append("</tr>");
	}

	html.append("</table></body></html>");
	return html;
}

void DiveLogsComExportDialog::uploadFinished(bool success, const QString &text)
{
	if (success) {
		ui->buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("Done"));
	}
	ui->txtResult->append(text);
}

void DiveLogsComExportDialog::updateProgress(qreal current, qreal total)
{
	ui->progressBar->setRange(0, lrint(total));
	ui->progressBar->setValue(lrint(current));
	QString progressMessage;
	progressMessage.append("Transferring data ");
	progressMessage.append(QString::number(current * 100));
	progressMessage.append("%...");
	ui->txtResult->append(progressMessage);
}

void DiveLogsComExportDialog::uploadStatus(const QString &text)
{
	ui->txtResult->append(text);
}

void DiveLogsComExportDialog::doUpload()
{
	//Store current settings
	ui->txtResult->clear();
	ui->txtResult->setText("Saving preferences...");
	QString uid = ui->txtUID->text();
	qPrefCloudStorage::set_divelogscom_uid(uid);

	//Change UI into results mode
	ui->frameConfigure->setVisible(false);
	ui->frameResults->setVisible(true);
	ui->progressBar->setVisible(true);
	ui->progressBar->reset();
	ui->progressBar->setRange(0, 0);

	ui->txtResult->append(tr("Starting Upload..."));

	if (!initialised) {
		connect(uploadDiveLogsCom::instance(), SIGNAL(uploadFinish(bool, const QString &)),
				this, SLOT(uploadFinished(bool, const QString &)));
		connect(uploadDiveLogsCom::instance(), SIGNAL(uploadProgress(qreal, qreal)),
				this, SLOT(updateProgress(qreal, qreal)));
		connect(uploadDiveLogsCom::instance(), SIGNAL(uploadStatus(const QString &)),
				this, SLOT(uploadStatus(const QString &)));
		initialised = true;
	}

	uploadDiveLogsCom::instance()->doUpload(exportSelected, uid);

	//connect(uploadDiveLogsCom::instance(), SIGNAL(uploadFinish(bool, const QString &, const QByteArray &)),
	//		this, SLOT(finishedSlot(bool, const QString &, const QByteArray &)));

	// Not implemented in the UI, but would be nice to have
	//connect(uploadDiveLogsDE::instance(), SIGNAL(uploadProgress(qreal, qreal)),
	//		this, SLOT(updateProgress(qreal, qreal)));
	//connect(uploadDiveLogsDE::instance(), SIGNAL(uploadStatus(const QString &)),
	//		this, SLOT(uploadStatus(const QString &)));
}
