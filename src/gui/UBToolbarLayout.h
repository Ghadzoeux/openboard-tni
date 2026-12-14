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

#ifndef UBTOOLBARLAYOUT_H_
#define UBTOOLBARLAYOUT_H_

#include <functional>

#include <QHash>
#include <QList>
#include <QPointer>
#include <QStringList>
#include <QWidget>

class QAction;
class QListWidget;
class QToolBar;

/**
 * openboard-tni (tni-8) : ordre et affichage des éléments de la barre d'outils du tableau,
 * réglables dans les Préférences (onglet « Barre d'outils ») et mémorisés.
 *
 * Chaque élément est identifié par le nom d'objet de son action (ex. « actionBack »).
 */
class UBToolbarLayout
{
    public:
        // à appeler une fois la barre construite : mémorise l'ordre d'origine puis applique les réglages
        static void init(QToolBar* toolbar);

        // réglages faits directement sur les boutons de la barre (menus déroulants, palettes) : Qt recrée
        // les boutons à chaque réorganisation, ces réglages sont donc rejoués après chaque reconstruction
        static void setAfterRebuild(std::function<void()> callback);

        static QStringList defaultOrder();
        static QStringList currentOrder();      // ordre enregistré (complété des éléments inconnus)
        static QStringList hiddenItems();
        static QString label(const QString& id);

        static void apply(const QStringList& order, const QStringList& hidden);
        static void resetToDefault();

    private:
        static void rebuild();

        static QPointer<QToolBar> sToolbar;
        static std::function<void()> sAfterRebuild;
        static QList<QAction*> sDefaultActions;
        static QHash<QString, QAction*> sActionsById;
};


/**
 * Onglet « Barre d'outils » des Préférences.
 */
class UBToolbarPreferencesTab : public QWidget
{
    Q_OBJECT

    public:
        explicit UBToolbarPreferencesTab(QWidget* parent = nullptr);

    protected:
        void showEvent(QShowEvent* event) override;

    private slots:
        void moveUp();
        void moveDown();
        void resetOrder();
        void saveFromList();

    private:
        void reload();
        void moveCurrent(int delta);

        QListWidget* mList;
        bool mLoading;
};

#endif /* UBTOOLBARLAYOUT_H_ */
