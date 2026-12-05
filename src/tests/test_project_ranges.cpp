#include <cstdlib>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string>

#include "OProject.h"
#include "backend/IOMixer.h"

class RangeTestMixer : public IOMixer {
public:
    int Connect(std::string) override { return 0; }
    int Disconnect() override { return 0; }
    int IsConnected() override { return 0; }
    int Start() override { return 0; }
    void SetMessageHandler(IOMessageHandler*) override {}
    void PauseCallbackHandler(bool) override {}
    IOscMessage* AddCacheMessage(std::string, const char*) override { return nullptr; }
    IOscMessage* AddCacheMessage(std::string, const char*, const char*) override { return nullptr; }
    void ReleaseCacheMessage(std::string) override {}
    IOscMessage* GetCachedMessage(std::string) override { return nullptr; }
    void Save(std::string) override {}
    void Load(std::string) override {}
    bool ReadAll() override { return true; }
    void WriteAll() override {}
    size_t GetCacheSize() override { return 0; }
    void DumpCache() override {}
    void SendFloat(std::string, float) override {}
    void SendInt(std::string, int) override {}
    void SendString(std::string, std::string) override {}
    void Send(std::string) override {}
};

int main() {
    std::filesystem::path location =
        std::filesystem::temp_directory_path() / "autox32_project_range_test";
    std::filesystem::remove_all(location);
    std::filesystem::create_directory(location);

    RangeTestMixer mixer;
    OProject project;
    project.SetMixer(&mixer);

    if (!project.AddRange(100, 200) ||
        project.AddRange(100, 200) ||
        !project.AddRange(300, 400)) {
        std::cerr << "Range duplicate or ID test failed." << std::endl;
        return EXIT_FAILURE;
    }

    if (!project.RemoveRange(0) || !project.AddRange(500, 600)) {
        std::cerr << "Range removal or lowest-free ID test failed." << std::endl;
        return EXIT_FAILURE;
    }

    std::vector<time_range>& ranges = project.GetRanges();
    if (ranges.size() != 2 ||
        ranges[0].m_id != "Range 2" ||
        ranges[1].m_id != "Range 1") {
        std::cerr << "Unexpected range IDs or size." << std::endl;
        return EXIT_FAILURE;
    }

    project.Save(location.string());

    OProject loaded;
    loaded.SetMixer(&mixer);
    if (loaded.Load(location.string()) != 0) {
        std::cerr << "Project range round-trip load failed." << std::endl;
        return EXIT_FAILURE;
    }

    std::vector<time_range>& loadedRanges = loaded.GetRanges();
    if (loadedRanges.size() != 2 ||
        loadedRanges[0].m_start != 300 ||
        loadedRanges[0].m_end != 400 ||
        loadedRanges[0].m_id != "Range 2" ||
        loadedRanges[1].m_start != 500 ||
        loadedRanges[1].m_end != 600 ||
        loadedRanges[1].m_id != "Range 1") {
        std::cerr << "Saved ranges did not round-trip correctly." << std::endl;
        return EXIT_FAILURE;
    }

    std::swap(loadedRanges[0], loadedRanges[1]);
    time_range* selectedForSort = loaded.SelectRange(0);
    if (!selectedForSort || selectedForSort->m_id != "Range 1" ||
        !loaded.SortRangesByStart() ||
        loaded.GetRanges()[0].m_start != 300 ||
        loaded.GetRanges()[1].m_start != 500 ||
        loaded.GetSelectedRangeIndex() != std::optional<size_t>(1) ||
        loaded.GetRanges()[*loaded.GetSelectedRangeIndex()].m_id != "Range 1" ||
        loaded.SortRangesByStart()) {
        std::cerr << "Range sorting or selected-range preservation failed." << std::endl;
        return EXIT_FAILURE;
    }
    loaded.Save(location.string());
    OProject sortedRanges;
    sortedRanges.SetMixer(&mixer);
    if (sortedRanges.Load(location.string()) != 0 ||
        sortedRanges.GetRanges().size() != 2 ||
        sortedRanges.GetRanges()[0].m_start != 300 ||
        sortedRanges.GetRanges()[1].m_start != 500) {
        std::cerr << "Sorted range order was not persisted." << std::endl;
        return EXIT_FAILURE;
    }

    OProject emptyProject;
    if (emptyProject.GetNextRange() != nullptr) {
        std::cerr << "Empty range list should not select a range." << std::endl;
        return EXIT_FAILURE;
    }
    if (emptyProject.RemoveSelectedRange()) {
        std::cerr << "Deleting with no selected range should do nothing." << std::endl;
        return EXIT_FAILURE;
    }

    time_range* selected = loaded.GetNextRange();
    if (!selected || selected->m_id != "Range 2") {
        std::cerr << "Range cycling did not start at the first stored range." << std::endl;
        return EXIT_FAILURE;
    }
    selected = loaded.GetNextRange();
    if (!selected || selected->m_id != "Range 1") {
        std::cerr << "Range cycling did not advance to the next range." << std::endl;
        return EXIT_FAILURE;
    }
    selected = loaded.GetNextRange();
    if (!selected || selected->m_id != "Range 2") {
        std::cerr << "Range cycling did not wrap to the first range." << std::endl;
        return EXIT_FAILURE;
    }

    selected = loaded.SelectRange(0);
    if (!selected || selected->m_id != "Range 2") {
        std::cerr << "Selecting a range for preview failed." << std::endl;
        return EXIT_FAILURE;
    }
    selected = loaded.GetNextRange();
    if (!selected || selected->m_id != "Range 1") {
        std::cerr << "Range cycling did not advance after the initial selection." << std::endl;
        return EXIT_FAILURE;
    }

    selected = loaded.SelectRange(1);
    if (!selected || selected->m_id != "Range 1" ||
        loaded.GetSelectedRangeIndex() != std::optional<size_t>(1) ||
        !loaded.SetRangeId(1, "Verse")) {
        std::cerr << "Direct range selection or rename failed." << std::endl;
        return EXIT_FAILURE;
    }
    if (loaded.SelectRange(2) != nullptr ||
        loaded.GetSelectedRangeIndex() != std::optional<size_t>(1)) {
        std::cerr << "Invalid direct range selection changed the selection." << std::endl;
        return EXIT_FAILURE;
    }

    daw_range* activeRange = loaded.GetTimeRange();
    activeRange->m_loopstart = 700;
    activeRange->m_loopend = 800;
    if (!loaded.RemoveSelectedRange() ||
        activeRange->m_loopstart != 700 ||
        activeRange->m_loopend != 800 ||
        loaded.GetRanges().size() != 1) {
        std::cerr << "Deleting a stored range changed the active loop or failed." << std::endl;
        return EXIT_FAILURE;
    }

    selected = loaded.GetNextRange();
    if (!selected || selected->m_id != "Range 2") {
        std::cerr << "Range cycling did not restart from the first remaining range." << std::endl;
        return EXIT_FAILURE;
    }

    loaded.Save(location.string());
    OProject afterDeletion;
    afterDeletion.SetMixer(&mixer);
    if (afterDeletion.Load(location.string()) != 0 ||
        afterDeletion.GetRanges().size() != 1 ||
        afterDeletion.GetRanges()[0].m_id != "Range 2") {
        std::cerr << "Stored range deletion was not persisted." << std::endl;
        return EXIT_FAILURE;
    }

    std::filesystem::remove_all(location);
    std::cout << "Project range tests passed." << std::endl;
    return EXIT_SUCCESS;
}
