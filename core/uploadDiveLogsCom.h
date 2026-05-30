// SPDX-License-Identifier: GPL-2.0
#ifndef UPLOADDIVELOGSCOM_H
#define UPLOADDIVELOGSCOM_H
#include <QNetworkReply>
#include <QHttpMultiPart>
#include <QTimer>
#include "core/membuffer.h"

class uploadDiveLogsCom : public QObject {
	Q_OBJECT
	
public:
	static uploadDiveLogsCom *instance();
	void checkUserID(const QString &uid);
	void doUpload(bool selected, const QString &uid);

private slots:
	void checkUserIDFinishedSlot();
	void checkUserIDTimeoutSlot();
	void checkUserIDErrorSlot(QNetworkReply::NetworkError error);
	void updateProgressSlot(qint64 current, qint64 total);
	void uploadFinishedSlot();
	void uploadTimeoutSlot();
	void uploadErrorSlot(QNetworkReply::NetworkError error);
	// void loginFinishedSlot();
	// void loginTimeoutSlot();
	// void loginErrorSlot(QNetworkReply::NetworkError error);

signals:
	void checkUserIDFinish(bool success, const QString &text);
	void uploadFinish(bool success, const QString &text);
	void uploadProgress(qreal percentage, qreal total);
	void uploadStatus(const QString &text);
	
private:
	uploadDiveLogsCom();

	// void uploadDives(const QString &userid, const QString &password);

	// only to be used in desktop-widgets::subsurfacewebservices
	// bool prepareDives(bool selected);

	membuffer mb_json;
	QNetworkReply *replyUser;
	QNetworkReply *reply;
	QHttpMultiPart *multipart;
	QTimer timeout;
};

#endif // UPLOADDIVELOGSCOM_H
