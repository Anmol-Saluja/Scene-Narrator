#include <QtTest>

#include "scenemodel.h"
#include "sceneparser.h"

class TestSceneParser : public QObject
{
    Q_OBJECT
private slots:
    void splitsAtHeadings()
    {
        const auto scenes = parseScenes(QStringLiteral(
            "Title page text\n\nINT. KITCHEN - NIGHT\nAsha cooks.\n\next. street - day\nRain.\n"));
        QCOMPARE(scenes.size(), 2);
        QCOMPARE(scenes[0].heading, QStringLiteral("INT. KITCHEN - NIGHT"));
        QCOMPARE(scenes[0].body, QStringLiteral("Asha cooks."));
        QCOMPARE(scenes[0].startLine, 2);
        QCOMPARE(scenes[1].heading, QStringLiteral("EXT. STREET - DAY"));
    }
    void recognisesAllHeadingForms_data()
    {
        QTest::addColumn<QString>("line");
        QTest::addColumn<bool>("heading");
        QTest::newRow("int") << "INT. ROOM" << true;
        QTest::newRow("int/ext") << "INT./EXT. CAR - MOVING" << true;
        QTest::newRow("i/e") << "I/E. CAR" << true;
        QTest::newRow("est") << "EST. CITY SKYLINE" << true;
        QTest::newRow("forced") << ".FLASHBACK" << true;
        QTest::newRow("ellipsis") << "...and then" << false;
        QTest::newRow("dialogue") << "Interesting." << false;
        QTest::newRow("internal") << "INTERNAL MEMO" << false;
    }
    void recognisesAllHeadingForms()
    {
        QFETCH(QString, line);
        QFETCH(bool, heading);
        QCOMPARE(parseScenes(line + QStringLiteral("\nbody")).size(), heading ? 1 : 0);
    }
    void forcedHeadingDropsDot()
    {
        QCOMPARE(parseScenes(QStringLiteral(".flashback")).first().heading, QStringLiteral("FLASHBACK"));
    }
    void modelUpdatesWithText()
    {
        SceneModel model;
        QSignalSpy count(&model, &SceneModel::countChanged);
        model.setText(QStringLiteral("INT. A\nx\nEXT. B\ny"));
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(count.count(), 1);
        QCOMPARE(model.data(model.index(1), SceneModel::HeadingRole).toString(), QStringLiteral("EXT. B"));
        QCOMPARE(model.sceneText(0), QStringLiteral("INT. A\n\nx"));
        QVERIFY(model.sceneText(5).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestSceneParser)
#include "tst_sceneparser.moc"
