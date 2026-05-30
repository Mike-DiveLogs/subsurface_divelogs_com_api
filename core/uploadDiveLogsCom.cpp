// SPDX-License-Identifier: GPL-2.0
#include "uploadDiveLogsCom.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>
#include "core/membuffer.h"
#include "core/settings/qPrefCloudStorage.h"
#include "core/qthelper.h"
#include "core/cloudstorage.h"
#include "core/dive.h"
#include "core/errorhelper.h"


uploadDiveLogsCom *uploadDiveLogsCom::instance()
{
	static uploadDiveLogsCom *self = new uploadDiveLogsCom;

	return self;
}


uploadDiveLogsCom::uploadDiveLogsCom():
	replyUser(NULL),
	reply(NULL)
{
	timeout.setSingleShot(true);
}


void uploadDiveLogsCom::checkUserID(const QString &uid)
{

	QNetworkRequest request;
	//request.setUrl(QUrl("http://localhost:8080/divelogs/divelog/api/user"));
	request.setUrl(QUrl("https://divelogs.com/divelog/api/user"));
	request.setRawHeader("User-Agent", getUserAgent().toUtf8());
	request.setRawHeader("Content-Type", "application/xml");
	if (uid.length() != 0)
		request.setRawHeader("X-UID", uid.toUtf8());

	// Execute async.
	QByteArray xml_data;
	replyUser = manager()->post(request, xml_data);

	// connect signals from upload process
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	connect(replyUser, &QNetworkReply::finished, this, &uploadDiveLogsCom::checkUserIDFinishedSlot);
	connect(replyUser, &QNetworkReply::errorOccurred, this, &uploadDiveLogsCom::checkUserIDErrorSlot);
	connect(&timeout, &QTimer::timeout, this, &uploadDiveLogsCom::checkUserIDTimeoutSlot);
#else
	connect(replyUser, SIGNAL(finished()), this, SLOT(checkUserIDFinishedSlot()));
	connect(replyUser, SIGNAL(error(QNetworkReply::NetworkError)), this,
			SLOT(checkUserIDErrorSlot(QNetworkReply::NetworkError)));
	connect(&timeout, SIGNAL(timeout()), this, SLOT(checkUserIDTimeoutSlot()));
#endif
	timeout.start(30000); // 30s

}

void uploadDiveLogsCom::doUpload(bool selected, const QString &uid)
{
	//generate json
	membuffer buf;

	emit uploadStatus(tr("Building XML to upload"));

	save_dives_export(&buf, selected, false);
	QByteArray xml_data(buf.buffer, buf.len);

	//export_list_as_JS(&buf, NULL, selected, false);
	//QByteArray json_data(buf.buffer, buf.len);

	//Request to server
	emit uploadStatus(tr("Sending to divelogs.com"));

	QNetworkRequest request;
	//request.setUrl(QUrl("http://localhost:8080/divelogs/divelog/api/upload"));
	request.setUrl(QUrl("https://divelogs.com/divelog/api/upload"));
	request.setRawHeader("User-Agent", getUserAgent().toUtf8());
	request.setRawHeader("Content-Type", "application/xml");
	if (uid.length() != 0)
		request.setRawHeader("X-UID", uid.toUtf8());

	// Execute async.
	reply = manager()->post(request, xml_data);

	// connect signals from upload process
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	connect(reply, &QNetworkReply::finished, this, &uploadDiveLogsCom::uploadFinishedSlot);
	connect(reply, &QNetworkReply::errorOccurred, this, &uploadDiveLogsCom::uploadErrorSlot);
	connect(reply, &QNetworkReply::uploadProgress, this, &uploadDiveLogsCom::updateProgressSlot);
	connect(&timeout, &QTimer::timeout, this, &uploadDiveLogsCom::uploadTimeoutSlot);
#else
	connect(reply, SIGNAL(finished()), this, SLOT(uploadFinishedSlot()));
	connect(reply, SIGNAL(error(QNetworkReply::NetworkError)), this,
			SLOT(uploadErrorSlot(QNetworkReply::NetworkError)));
	connect(reply, SIGNAL(uploadProgress(qint64, qint64)), this,
			SLOT(updateProgressSlot(qint64, qint64)));
	connect(&timeout, SIGNAL(timeout()), this, SLOT(uploadTimeoutSlot()));
#endif
	timeout.start(30000); // 30s


	// QString err;
	//
	// // Clean up previous buffer if any
	// if (mb_json.buffer)
	// 	free(mb_json.buffer);
	// mb_json.len = 0;
	// mb_json.alloc = 0;
	// mb_json.buffer = NULL;
	//
	// // Make json with all dives, in divelogs.com format - use native Subsurface xml
	// if (!prepareDives(selected)) {
	// 	emit uploadFinish(false, tr("Cannot prepare dives, none selected?"));
	// 	timeout.stop();
	// 	return;
	// }
	//
	// // And upload it
	// uploadDives(userid, password);
}


// bool uploadDiveLogsCom::prepareDives(bool selected)
// {
// 	static const char errPrefix[] = "divelogs.com-upload:";
//
// 	xsltStylesheetPtr xslt_divelogs = NULL;
// 	xsltStylesheetPtr xslt_json = NULL;
//
// 	emit uploadStatus(tr("building json to upload"));
//
// 	xslt_divelogs = get_stylesheet("divelogs-export.xslt");
// 	if (!xslt_divelogs) {
// 		report_info("%s missing stylesheet", errPrefix);
// 		report_error("%s", qPrintable(tr("Stylesheet to export to divelogs.com is not found")));
// 		return false;
// 	}
//
// 	xslt_json = get_stylesheet("xml2json.xslt");
// 	if (!xslt_json) {
// 		report_info("%s missing stylesheet", errPrefix);
// 		report_error("%s", qPrintable(tr("Stylesheet to export to json is not found")));
// 		return false;
// 	}
//
// 	put_string(&mb_json, "[");
//
// 	/* walk the dive list in chronological order */
// 	for (auto [i, dive]: enumerated_range(divelog.dives)) {
// 		int streamsize;
// 		char *membuf;
// 		xmlDoc *transformed;
// 		membuffer mb;
// 		struct xml_params *params = alloc_xml_params();
//
// 		/*
// 		 * Get the i'th dive in XML format so we can process it.
// 		 * We need to save to a file before we can reload it back into memory...
// 		 */
// 		if (selected && !dive->selected) {
// 			free_xml_params(params);
// 			continue;
// 		}
//
// 		/* add the dive */
// 		struct dive_site *ds = dive->dive_site;
//
// 		if (ds) {
// 			put_format(&mb, "<divelog><divesites><site uuid='%8x' name='", ds->uuid);
// 			put_quoted(&mb, ds->name.c_str(), 1, 0);
// 			put_format(&mb, "'");
// 			put_location(&mb, &ds->location, " gps='", "'");
// 			put_format(&mb, ">\n");
// 			for (int i = 0; i < 3; i++) {
// 				if (prefs.geocoding.category[i] == TC_NONE)
// 					continue;
// 				for (auto const &t: ds->taxonomy) {
// 					if (t.category == prefs.geocoding.category[i] && !t.value.empty()) {
// 						put_format(&mb, "  <geo cat='%d'", t.category);
// 						put_format(&mb, " origin='%d' value='", t.origin);
// 						put_quoted(&mb, t.value.c_str(), 1, 0);
// 						put_format(&mb, "'/>\n");
// 					}
// 				}
// 			}
// 			put_format(&mb, "</site>\n</divesites>\n");
// 		}
//
// 		save_one_dive_to_mb(&mb, *dive, false);
//
// 		if (ds) {
// 			put_format(&mb, "</divelog>\n");
// 		}
// 		/*
// 		 * Parse the memory buffer into XML document and
// 		 * transform it to divelogs.de format, then transforming the XML
// 		 * into JSON, finally dumping the JSON into a character buffer.
// 		 */
// 		// probably simplifying this!
// 		xmlDoc *doc = xmlReadMemory(mb.buffer, mb.len, "divelog", NULL, XML_PARSE_HUGE);
// 		if (!doc) {
// 			report_info("%s could not parse back into memory the XML file we've just created!", errPrefix);
// 			report_error("%s", qPrintable(tr("internal error")));
// 			xsltFreeStylesheet(xslt_divelogs);
// 			xsltFreeStylesheet(xslt_json);
// 			free_xml_params(params);
// 			return false;
// 		}
//
// 		xml_params_add_int(params, "allcylinders", prefs.include_unused_tanks);
// 		transformed = xsltApplyStylesheet(xslt_divelogs, doc, xml_params_get(params));
// 		free_xml_params(params);
// 		if (!transformed) {
// 			report_info("%s XSLT transform failed for dive: %d", errPrefix, i);
// 			report_error("%s", qPrintable(tr("Conversion of dive %1 to divelogs.de format failed").arg(i)));
// 			continue;
// 		}
// 		xmlDocDumpMemory(transformed, (xmlChar **)&membuf, &streamsize);
// 		xmlFreeDoc(doc);
// 		xmlFreeDoc(transformed);
//
// 		doc = xmlReadMemory(membuf, streamsize, "divelogsdata", NULL, XML_PARSE_HUGE);
// 		free(membuf);
// 		if (!doc) {
// 			report_info("%s could not parse back into memory the XML file we've just created!", errPrefix);
// 			report_error("%s", qPrintable(tr("internal error")));
// 			xsltFreeStylesheet(xslt_divelogs);
// 			xsltFreeStylesheet(xslt_json);
// 			return false;
// 		}
// 		transformed = xsltApplyStylesheet(xslt_json, doc, NULL);
// 		if (!transformed) {
// 			report_info("%s XSLT transform failed for dive: %d", errPrefix, i);
// 			report_error("%s", qPrintable(tr("Conversion of dive %1 to divelogs.de format failed").arg(i)));
// 			continue;
// 		}
// 		xsltSaveResultToString((xmlChar **)&membuf, &streamsize, transformed, xslt_json);
// 		xmlFreeDoc(doc);
// 		xmlFreeDoc(transformed);
//
// 		/*
// 		 * Save the JSON into the JSON list object.
// 		 */
// 		put_bytes(&mb_json, membuf, streamsize);
// 		put_string(&mb_json, ",");
// 		free(membuf);
// 	}
// 	mb_json.len--; // remove last comma
//
// 	// Wrap the JSON array
// 	put_string(&mb_json, "]");
//
// 	xsltFreeStylesheet(xslt_divelogs);
// 	xsltFreeStylesheet(xslt_json);
// 	return true;
// }
//
//
// void uploadDiveLogsCom::uploadDives(const QString &userid, const QString &password)
// {
// 	QHttpPart part1, part2;
// 	static QNetworkRequest request;
// 	QString args;
//
// 	// Check if there is an earlier request open
// 	if (reply != NULL && reply->isOpen()) {
// 		reply->abort();
// 		delete reply;
// 		reply = NULL;
// 	}
// 	if (multipart != NULL) {
// 		delete multipart;
// 		multipart = NULL;
// 	}
// 	multipart = new QHttpMultiPart(QHttpMultiPart::FormDataType);
//
// 	emit uploadStatus(tr("Logging in to divelogs.com"));
//
// 	// First get the token
// 	// Add userid
// 	args = "form-data; name=\"user\"";
// 	part1.setRawHeader("Content-Disposition", args.toLatin1());
// 	part1.setBody(userid.toUtf8());
// 	multipart->append(part1);
// 	// Add password
// 	args = "form-data; name=\"pass\"";
// 	part2.setRawHeader("Content-Disposition", args.toLatin1());
// 	part2.setBody(password.toUtf8());
// 	multipart->append(part2);
//
// 	request.setUrl(QUrl("https://www.divelogs.com/divelog/api/login"));
// 	request.setRawHeader("Accept", "*/*");
// 	request.setRawHeader("User-Agent", getUserAgent().toUtf8());
//
// 	// Execute async.
// 	reply = manager()->post(request, multipart);
//
// 	// connect signals from login process
// #if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
// 	connect(reply, &QNetworkReply::finished, this, &uploadDiveLogsCom::loginFinishedSlot);
// 	connect(reply, &QNetworkReply::errorOccurred, this, &uploadDiveLogsCom::loginErrorSlot);
// 	connect(&timeout, &QTimer::timeout, this, &uploadDiveLogsCom::loginTimeoutSlot);
// #else
//
// 	connect(reply, SIGNAL(finished()), this, SLOT(loginFinishedSlot()));
// 	connect(reply, SIGNAL(error(QNetworkReply::NetworkError)), this,
// 		SLOT(loginErrorSlot(QNetworkReply::NetworkError)));
// 	connect(&timeout, SIGNAL(timeout()), this, SLOT(loginTimeoutSlot()));
// #endif
// 	timeout.start(30000); // 30s
// }
//
//
//
// void uploadDiveLogsCom::loginFinishedSlot()
// {
// 	QString err;
// 	QByteArray json_data(mb_json.buffer, mb_json.len);
// 	QString token;
// 	QString args;
// 	static QNetworkRequest request;
//
// 	if (!reply)
// 		return;
//
// 	timeout.stop();
// 	err = tr("Login successful");
// 	emit uploadStatus(err);
//
// 	// read the token from the reply
// 	QByteArray response_data = reply->readAll();
// 	// parse json to get token
// 	QJsonDocument jsonDoc = QJsonDocument::fromJson(response_data);
// 	if (jsonDoc.isNull() || !jsonDoc.isObject()) {
// 		err = tr("Invalid login response from divelogs.com");
// 		report_error("%s", qPrintable(err));
// 		emit uploadFinish(false, err);
// 		return;
// 	}
// 	QJsonObject jsonObj = jsonDoc.object();
// 	if (!jsonObj.contains("bearer_token") || !jsonObj["bearer_token"].isString()) {
// 		err = tr("Login failed: no token received");
// 		report_error("%s", qPrintable(err));
// 		emit uploadFinish(false, err);
// 		return;
// 	}
// 	token = jsonObj["bearer_token"].toString();
//
// 	// Now upload the dives
// 	emit uploadStatus(tr("Uploading dives"));
//
// 	// Prepare header bearer token
// 	args = "Bearer " + token;
// 	request.setRawHeader("Authorization", args.toUtf8());
//
// 	// Prepare network request
// 	request.setUrl(QUrl("https://www.divelogs.com/divelog/api/dives"));
// 	request.setRawHeader("Accept", "*/*");
// 	request.setRawHeader("Content-Type", "application/json");
// 	request.setRawHeader("User-Agent", getUserAgent().toUtf8());
//
// 	// Execute async.
// 	reply = manager()->post(request, json_data);
//
// 	// connect signals from upload process
// #if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
// 	connect(reply, &QNetworkReply::finished, this, &uploadDiveLogsCom::uploadFinishedSlot);
// 	connect(reply, &QNetworkReply::errorOccurred, this, &uploadDiveLogsCom::uploadErrorSlot);
// 	connect(reply, &QNetworkReply::uploadProgress, this, &uploadDiveLogsCom::updateProgressSlot);
// 	connect(&timeout, &QTimer::timeout, this, &uploadDiveLogsCom::uploadTimeoutSlot);
// #else
//
// 	connect(reply, SIGNAL(finished()), this, SLOT(uploadFinishedSlot()));
// 	connect(reply, SIGNAL(error(QNetworkReply::NetworkError)), this,
// 		SLOT(uploadErrorSlot(QNetworkReply::NetworkError)));
// 	connect(reply, SIGNAL(uploadProgress(qint64, qint64)), this,
// 		SLOT(updateProgressSlot(qint64, qint64)));
// 	connect(&timeout, SIGNAL(timeout()), this, SLOT(uploadTimeoutSlot()));
// #endif
// 	timeout.start(30000); // 30s
// 	return;
// }
//
// void uploadDiveLogsCom::loginTimeoutSlot()
// {
// 	timeout.stop();
// 	if (reply) {
// 		reply->deleteLater();
// 		reply = NULL;
// 	}
// 	QString err(tr("divelogs.com is not responding"));
// 	report_error("%s", qPrintable(err));
// 	emit uploadFinish(false, err);
// }
//
//
// void uploadDiveLogsCom::loginErrorSlot(QNetworkReply::NetworkError error)
// {
// 	timeout.stop();
// 	if (reply) {
// 		reply->deleteLater();
// 		reply = NULL;
// 	}
// 	if (error == QNetworkReply::AuthenticationRequiredError) {
// 		QString err(tr("Login failed: invalid username or password"));
// 		report_error("%s", qPrintable(err));
// 		emit uploadFinish(false, err);
// 		return;
// 	}
// 	QString err(tr("network error %1").arg(error));
// 	report_error("%s", qPrintable(err));
// 	emit uploadFinish(false, err);
// }
//

void uploadDiveLogsCom::updateProgressSlot(qint64 current, qint64 total)
{
	if (!reply)
		return;

	if (total <= 0 || current <= 0)
		return;

	// Calculate percentage as 0.x (values between 0.0 and 1.0)
	// And signal whoever wants to know
	qreal percentage = (float)current / (float)total;
	emit uploadProgress(percentage, 1.0);

	// reset the timer: 30 seconds after we last got any data
	timeout.start();
}


void uploadDiveLogsCom::checkUserIDFinishedSlot()
{
	QString err;
	QString statusText;
	QString userDetails;
	QString autoImport;

	if (!replyUser)
		return;

	QByteArray response_data = replyUser->readAll();
	QJsonDocument jsonDoc = QJsonDocument::fromJson(response_data);

	if (jsonDoc.isNull() || !jsonDoc.isObject()) {
		err = "Invalid response from divelogs.com";
		emit checkUserIDFinish(false, err);
		return;
	}
	QJsonObject jsonObj = jsonDoc.object();
	if (!jsonObj.contains("status") || !jsonObj["status"].isString()) {
		err = "Check failed: no user status received";
		emit checkUserIDFinish(false, err);
		return;
	}
	statusText = jsonObj["status"].toString();

	if (statusText != "ok") {
		err = "Check failed: user status on divelogs.com not ok, please logon and check user ID";
		emit checkUserIDFinish(false, err);
		return;
	}

	userDetails.append("Matched to divelogs.com user: <b>");
	userDetails.append(jsonObj["diver"].toString());
	userDetails.append("</b>");
	autoImport = jsonObj["autoimport"].toString();
	if (autoImport == "true") {
		userDetails.append("<br><br><b>Bypass Import Preview is active!</b><br>");
		userDetails.append("<i>When importing to divelogs.com, your dives <b>will not</b> be placed in a preview queue for you to check when you next logon. Any new dives will flow straight into your dive log. Please note: if you wish to import changes to existing dives, you must switch this setting off in your divelogs.com profile and use the Import Preview feature.</i>");
	}

	timeout.stop();
	emit checkUserIDFinish(true, userDetails);
}


void uploadDiveLogsCom::checkUserIDTimeoutSlot()
{
	timeout.stop();
	if (replyUser) {
		replyUser->deleteLater();
		replyUser = NULL;
	}
	QString err(tr("divelogs.com not responding"));
	emit checkUserIDFinish(false, err);
}


void uploadDiveLogsCom::checkUserIDErrorSlot(QNetworkReply::NetworkError error)
{
	timeout.stop();
	int statusCode = 0;
	if (replyUser) {
		statusCode = replyUser->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
		replyUser->deleteLater();
		replyUser = NULL;
	}
	if (statusCode == 401) {
		emit checkUserIDFinish(false, tr("Unknown User ID"));
	} else if (statusCode == 500) {
		emit checkUserIDFinish(false, tr("Divelogs.com has hit a problem when trying to process the import. It's been logged. Please reach out to divelogs.com for support."));
	} else {
		QString err(tr("network error %1").arg(error));
		emit checkUserIDFinish(false, err);
	}

}


void uploadDiveLogsCom::uploadFinishedSlot()
{
	QString err;
	QString statusText;

	if (!reply)
		return;

	QByteArray response_data = reply->readAll();
	QJsonDocument jsonDoc = QJsonDocument::fromJson(response_data);

	if (jsonDoc.isNull() || !jsonDoc.isObject()) {
		err = tr("Invalid response from divelogs.com");
		emit uploadFinish(false, err);
		return;
	}
	QJsonObject jsonObj = jsonDoc.object();
	if (!jsonObj.contains("status") || !jsonObj["status"].isString()) {
		err = tr("Upload failed: no status received");
		emit uploadFinish(false, err);
		return;
	}
	statusText = jsonObj["status"].toString();

	timeout.stop();
	emit uploadFinish(true, statusText);
}


void uploadDiveLogsCom::uploadTimeoutSlot()
{
	timeout.stop();
	if (reply) {
		reply->deleteLater();
		reply = NULL;
	}
	QString err(tr("divelogs.com not responding"));
	report_error("%s", qPrintable(err));
	emit uploadFinish(false, err);
}


void uploadDiveLogsCom::uploadErrorSlot(QNetworkReply::NetworkError error)
{
	timeout.stop();
	if (reply) {
		reply->deleteLater();
		reply = NULL;
	}
	QString err(tr("network error %1").arg(error));
	report_error("%s", qPrintable(err));
	emit uploadFinish(false, err);
}
