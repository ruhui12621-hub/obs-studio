#pragma once

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QProcessEnvironment>

// A bundle owns its Chiaki path. Separately installed OBS can opt in by environment.
inline void StartChiakiController()
{
	const QDir bin(QCoreApplication::applicationDirPath());
	const QDir root(QDir::cleanPath(bin.absoluteFilePath("../../..")));
	QString path;
	QFile manifest(root.filePath("manifest.json"));
	if (bin == QDir(root.filePath("OBS/bin/64bit")) && manifest.exists()) {
		if (!manifest.open(QIODevice::ReadOnly) || manifest.size() > 65536) {
			blog(LOG_WARNING, "Cannot read ChiakiForge manifest");
			return;
		}
		const auto bundle = QJsonDocument::fromJson(manifest.readAll()).object();
		if (bundle.value("format").toString() != "ChiakiForge/1") {
			blog(LOG_WARNING, "Invalid ChiakiForge manifest");
			return;
		}
		const auto hashes = bundle.value("executables").toObject();
		const auto expected = hashes.value("Chiaki").toString().toLatin1().toLower();
		path = QDir::cleanPath(root.filePath("Chiaki/chiaki-ng-Win/chiaki.exe"));
		QFile file(path);
		QCryptographicHash hash(QCryptographicHash::Sha256);
		if (expected.size() != 64 || !file.open(QIODevice::ReadOnly) || !hash.addData(&file) ||
		    hash.result().toHex() != expected) {
			blog(LOG_WARNING, "ChiakiForge controller missing or checksum mismatch");
			return;
		}
	} else {
		path = qEnvironmentVariable("CHIAKI_CONTROLLER_EXE");
		if (path.isEmpty())
			return;
	}

	const QFileInfo exe(path);
	if (!exe.isAbsolute() || !exe.isFile() || exe.fileName().compare("chiaki.exe", Qt::CaseInsensitive)) {
		blog(LOG_WARNING, "Invalid CHIAKI_CONTROLLER_EXE");
		return;
	}

	QProcess child;
	child.setProgram(exe.absoluteFilePath());
	child.setWorkingDirectory(exe.absolutePath());
	child.setArguments({"--controller-only", "--parent-pid", QString::number(QCoreApplication::applicationPid())});
	auto env = QProcessEnvironment::systemEnvironment();
	for (const auto *key : {"QT_PLUGIN_PATH", "QT_QPA_PLATFORM_PLUGIN_PATH", "QML_IMPORT_PATH", "QML2_IMPORT_PATH"})
		env.remove(key);
	child.setProcessEnvironment(env);
	if (!child.startDetached())
		blog(LOG_WARNING, "Could not start Chiaki controller: %s", qUtf8Printable(child.errorString()));
}
