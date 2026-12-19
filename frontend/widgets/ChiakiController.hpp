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

// The launcher supplies the verified absolute path. Direct starts of the
// portable bundle can also use the fixed layout and its executable digest.
inline void StartChiakiController()
{
	const QDir bin(QCoreApplication::applicationDirPath());
	QString path = qEnvironmentVariable("CHIAKI_CONTROLLER_EXE");
	bool bundle = qEnvironmentVariableIsSet("CHIAKIFORGE_CONTROLLER");
	if (path.isEmpty()) {
		const QDir root(bin.absoluteFilePath("../../../"));
		QFile manifest(root.filePath("manifest.json"));
		if (!QFileInfo::exists(root.filePath("ChiakiForge.exe")) || !manifest.open(QIODevice::ReadOnly))
			return;

		const auto hashes = QJsonDocument::fromJson(manifest.readAll()).object().value("executables").toObject();
		const auto expected = hashes.value("Chiaki").toString().toLatin1().toLower();
		path = root.filePath("Chiaki/chiaki-ng-Win/chiaki.exe");
		QFile file(path);
		QCryptographicHash hash(QCryptographicHash::Sha256);
		if (expected.size() != 64 || !file.open(QIODevice::ReadOnly) || !hash.addData(&file) ||
		    hash.result().toHex() != expected) {
			blog(LOG_WARNING, "ChiakiForge controller missing or checksum mismatch");
			return;
		}
		bundle = true;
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
	if (bundle) {
		env.insert("SDL_XINPUT_ENABLED", "0");
		env.insert("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", "0x054c/0x0ce6");
	}
	child.setProcessEnvironment(env);
	if (!child.startDetached())
		blog(LOG_WARNING, "Could not start Chiaki controller: %s", qUtf8Printable(child.errorString()));
}
