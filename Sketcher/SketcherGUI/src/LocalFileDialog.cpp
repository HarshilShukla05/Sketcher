#include "LocalFileDialog.h"
#include "FileConverter.h"
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QPointer>
#include <QTemporaryDir>

void LocalFileDialog::openMesh(QWidget* parent, const QString& title, const QString& filter,
                               std::function<void(Mesh, const QString&)> complete) {
#ifdef Q_OS_WASM
    Q_UNUSED(title);
    const QPointer<QWidget> owner(parent);
    QFileDialog::getOpenFileContent(filter, [owner, complete = std::move(complete)]
                                 (const QString& filename, const QByteArray& contents) {
        if (!owner || filename.isEmpty()) return;
        const QFileInfo info(filename);
        const QString ext = info.suffix().toLower();
        QTemporaryDir directory;
        QFile file(directory.filePath("upload." + ext));
        Mesh mesh;
        if ((ext == "obj" || ext == "stl") && directory.isValid() && file.open(QIODevice::WriteOnly)
            && file.write(contents) == contents.size()) {
            file.close();
            mesh = FileConverter().load(file.fileName().toStdString());
        }
        complete(std::move(mesh), info.fileName());
    }, parent);
#else
    const QString path = QFileDialog::getOpenFileName(parent, title, {}, filter);
    if (!path.isEmpty()) complete(FileConverter().load(path.toStdString()), QFileInfo(path).fileName());
#endif
}

void LocalFileDialog::saveMesh(QWidget* parent, const Vertices& vertices, const Faces& faces,
                               std::function<void(const QString&, bool)> complete) {
#ifdef Q_OS_WASM
    auto* dialog = new QInputDialog(parent);
    dialog->setWindowTitle(QObject::tr("Save File"));
    dialog->setLabelText(QObject::tr("File name (.obj or .stl):"));
    dialog->setTextValue("sketcher.obj");
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    QObject::connect(dialog, &QInputDialog::textValueSelected, parent,
                    [vertices, faces, complete = std::move(complete)](const QString& entry) {
        QString filename = QFileInfo(entry.trimmed()).fileName();
        if (filename.isEmpty()) return;
        QString ext = QFileInfo(filename).suffix().toLower();
        if (ext.isEmpty()) {
            filename += ".obj";
            ext = "obj";
        }
        QTemporaryDir directory;
        const QString path = directory.filePath("download." + ext);
        QFile file(path);
        const bool success = (ext == "obj" || ext == "stl") && directory.isValid()
            && FileConverter().save(vertices, path.toStdString(), faces)
            && file.open(QIODevice::ReadOnly);
        if (success) QFileDialog::saveFileContent(file.readAll(), filename);
        complete(filename, success);
    });
    dialog->open();
#else
    const QString filters = faces.empty() ? "Wavefront OBJ (*.obj)" : "Wavefront OBJ (*.obj);;ASCII STL (*.stl)";
    QString filter;
    QString path = QFileDialog::getSaveFileName(parent, QObject::tr("Save File"), {}, filters, &filter);
    if (path.isEmpty()) return;
    if (QFileInfo(path).suffix().isEmpty()) path += filter.contains("*.stl") ? ".stl" : ".obj";
    complete(QFileInfo(path).fileName(), FileConverter().save(vertices, path.toStdString(), faces));
#endif
}
