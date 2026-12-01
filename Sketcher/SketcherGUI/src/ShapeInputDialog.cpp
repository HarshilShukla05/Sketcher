#include "ShapeInputDialog.h"
#include <QDialogButtonBox>
#include <QVBoxLayout>
#include <QDoubleValidator>
#include <QSpinBox>
#include <QLabel>
#include <QDebug>

int ShapeInputDialog::getInterpolationPoints() const {
    return interpolationPointSpinBox->value();
}

ShapeInputDialog::ShapeInputDialog(const QString &shapeType, QWidget *parent)
    : QDialog(parent) {
    setWindowTitle("Enter " + shapeType + " dimensions");

    QFormLayout *formLayout = new QFormLayout;
    QStringList parameters;
    
    if(shapeType == "Select Shape"){
        parameters = {"Cuboid", "Cylinder", "Sphere", "Bezier", "Polygon", "3DLine", "Polyline", "Triangle"};
    }
    else if (shapeType == "Cuboid") {
        parameters = {"Length", "Width", "Height"};
    } else if (shapeType == "Cylinder") {
        parameters = {"Radius", "Height", "Resolution"};
    } else if (shapeType == "Sphere") {
        parameters = {"Radius", "Segments"};
    } else if (shapeType == "Bezier") {
        // parameters = {"Number of interpolated points", "Number of Control Points"}
        // Control point count input
        QLabel *interpLabel = new QLabel("Interpolation Points:", this);
        interpolationPointSpinBox = new QSpinBox(this);
        interpolationPointSpinBox->setMinimum(10);
        interpolationPointSpinBox->setMaximum(1000);
        interpolationPointSpinBox->setValue(100); // default value
        formLayout->addRow(interpLabel, interpolationPointSpinBox);

        QLabel *label = new QLabel("Number of Control Points:");
        controlPointCountSpinBox = new QSpinBox(this);
        controlPointCountSpinBox->setMinimum(2);
        controlPointCountSpinBox->setMaximum(20);
        formLayout->addRow(label, controlPointCountSpinBox);


    }
    else if (shapeType == "Polygon") {
        parameters = {"Number of Sides", "Radius"};
    } 
    else if (shapeType == "3DLine") {
        parameters = {"X1", "Y1", "Z1", "X2", "Y2", "Z2"};
    }
    else if (shapeType == "Polyline") {

        numberOfSidesSpinBox = new QSpinBox(this);
        numberOfSidesSpinBox->setMinimum(2);
        numberOfSidesSpinBox->setMaximum(20);
        formLayout->addRow("Number of Points:", numberOfSidesSpinBox);


    }
    else if (shapeType == "Triangle") {
        parameters = {"X1", "Y1", "Z1", "X2", "Y2", "Z2", "X3", "Y3", "Z3"};
    }

    QSpinBox* countBox = controlPointCountSpinBox ? controlPointCountSpinBox : numberOfSidesSpinBox;
    if (countBox) {
        auto buildRows = [=](int count) {
            while (bezierControlFields.size() > count) {
                for (auto* field : bezierControlFields.takeLast()) formLayout->removeRow(field);
            }
            while (bezierControlFields.size() < count) {
                QVector<QLineEdit*> row;
                for (const QString& axis : {"X", "Y", "Z"}) {
                    auto* field = new QLineEdit("0", this);
                    field->setValidator(new QDoubleValidator(-1000, 1000, 3, field));
                    formLayout->addRow(QString("P%1 %2:").arg(bezierControlFields.size()).arg(axis), field);
                    row.append(field);
                }
                bezierControlFields.append(row);
            }
        };
        buildRows(countBox->value());
        connect(countBox, &QSpinBox::valueChanged, this, buildRows);
    }

    // For non-Bezier shapes
    for (const QString &param : parameters) {
        QLineEdit *lineEdit = new QLineEdit(this);
        if (param == "Segments" || param == "Resolution" || param == "Number of Sides") {
            lineEdit->setValidator(new QIntValidator(3, 256, lineEdit));
            lineEdit->setText(param == "Number of Sides" ? "6" : "24");
        } else {
            bool coordinate = shapeType == "3DLine";
            lineEdit->setValidator(new QDoubleValidator(coordinate ? -1000 : 0.001, 1000, 3, lineEdit));
            lineEdit->setText(coordinate && param.endsWith('1') ? "0" : "1");
        }
        formLayout->addRow(param + ":", lineEdit);
        inputFields[param] = lineEdit;
    }

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, [this]() {
        for (auto* field : findChildren<QLineEdit*>()) {
            if (!field->hasAcceptableInput()) { field->setFocus(); field->selectAll(); return; }
        }
        accept();
    });
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);

    setLayout(mainLayout);
}

QMap<QString, double> ShapeInputDialog::getInputs() const {
    QMap<QString, double> values;
    for (auto it = inputFields.begin(); it != inputFields.end(); ++it) {
        values[it.key()] = it.value()->text().toDouble();
    }
    return values;
}

QVector<QVector<double>> ShapeInputDialog::getBezierControlPoints() const {
    QVector<QVector<double>> controlPoints;
    for (const auto &row : bezierControlFields) {
        QVector<double> point;
        for (const auto &field : row) {
            point.append(field->text().toDouble());
        }
        controlPoints.append(point);
    }
    return controlPoints;
}

QVector<QVector<double>> ShapeInputDialog::getPolylinePoints() const {
    QVector<QVector<double>> points;
    for (const auto &row : bezierControlFields) {
        QVector<double> point;
        for (const auto &field : row) {
            point.append(field->text().toDouble());
        }
        points.append(point);
    }
    return points;
}
