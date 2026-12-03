/*
 * Copyright (C) 2015-2022 Département de l'Instruction Publique (DIP-SEM)
 *
 * Copyright (C) 2013 Open Education Foundation
 *
 * Copyright (C) 2010-2013 Groupement d'Intérêt Public pour
 * l'Education Numérique en Afrique (GIP ENA)
 *
 * This file is part of OpenBoard.
 *
 * OpenBoard is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License,
 * with a specific linking exception for the OpenSSL project's
 * "OpenSSL" library (or with modified versions of it that use the
 * same license as the "OpenSSL" library).
 *
 * OpenBoard is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with OpenBoard. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef UBSHAPETOOLBUTTON_H_
#define UBSHAPETOOLBUTTON_H_

#include <QColor>
#include <QIcon>
#include <QList>
#include <QPainterPath>
#include <QPointF>
#include <QToolButton>
#include <QVariant>

class QMenu;
class QWidget;

/**
 * openboard-tni : réglages de l'outil formes, enregistrés dans la configuration utilisateur.
 */
class UBShapeOptions
{
    public:
        enum Kind
        {
            Rectangle = 0,
            Square,
            Circle
        };

        static int kind();
        static void setKind(int kind);

        static bool rounded();
        static void setRounded(bool rounded);

        static bool outline();          // contour demandé par l'utilisateur
        static void setOutline(bool outline);

        static int fillIndex();         // -1 = pas de remplissage, sinon indice dans la palette du stylo
        static void setFillIndex(int index);

        // contour effectivement tracé : toujours vrai s'il n'y a pas de remplissage (forme invisible sinon)
        static bool effectiveOutline();

        // couleur de remplissage pour un fond clair ou foncé (invalide si pas de remplissage)
        static QColor fillColor(bool onDarkBackground);

        // contour géométrique de la forme tracée du point de départ au point courant
        static QPainterPath shapePath(const QPointF& start, const QPointF& end);
};


/**
 * openboard-tni : bouton « Forme » de la barre d'outils du tableau.
 *
 * Ouvre un panneau pour choisir la forme (rectangle, carré, cercle), les coins arrondis, le contour
 * et la couleur de remplissage. Choisir une forme active l'outil formes.
 */
class UBShapeToolButton : public QToolButton
{
    Q_OBJECT

    public:
        explicit UBShapeToolButton(QWidget *parent = nullptr);
        virtual ~UBShapeToolButton();

        void setLabel(const QString& label);

    public slots:
        void displayText(QVariant display);
        void refresh();
        void stylusToolChanged(int tool);

    private slots:
        void kindClicked();
        void roundedToggled(bool checked);
        void outlineToggled(bool checked);
        void fillClicked();

    private:
        void activateShapeTool();
        QIcon kindIcon(int kind) const;
        QIcon swatchIcon(const QColor& color, bool selected, bool none) const;

        QMenu*               mMenu;
        QList<QToolButton*>  mKindButtons;
        QToolButton*         mRoundedButton;
        QToolButton*         mOutlineButton;
        QList<QToolButton*>  mFillSwatches;   // indice 0 = « aucun », puis les couleurs 0..15
};

#endif /* UBSHAPETOOLBUTTON_H_ */
