#pragma once
#include <string>
#include <map>
#include <vector>
#include <utility>
#include <fstream>
#include <set>
#include <cctype>
#include <string_view>
#include <cstdint>
#include <random>
#include <algorithm>
#include <numeric>
#include <exception>

struct wordEntry {
	std::string ipa;
	std::string meaning;
	std::string bucket;
};

struct evolConfig {
	double driftRate = 0.0;
	double retentionRate = 0.0;
	uint32_t randomSeed = 42;
};

struct evolResult {
	std::vector<wordEntry> evolvedLexicon;
	std::vector<std::string> logEntries;
};

struct bucketRelation {
	std::string description;
	double relValue = 0.0;
};

struct typologyRules {
	std::map<std::pair<std::string, std::string>, bucketRelation> bucketShifts;
	std::set<std::string> pejorativeWords;
	std::set<std::string> ameliorativeWords;
	std::set<std::string> abstractWords;

	void addBucketShifts(
		const std::string& fromBucket,
		const std::string& toBucket,
		const std::string& description,
		const double relValue);

	void addPejoratives(std::initializer_list<std::string> words);

	void addAmelioratives(std::initializer_list<std::string> words);

	void addAbstractWords(std::initializer_list<std::string> words);
};

std::vector<wordEntry> loadLexiconCSV(
	const std::string& filePath,
	int meaningColumn,
	int ipaColumn,
	int bucketColumn,
	bool hasHeader);

std::set<std::string> loadWordListTXT(const std::string& filePath);

std::map<std::pair<std::string, std::string>, bucketRelation> loadBucketShiftsCSV(
	const std::string& filePath,
	bool hasHeader = true);

typologyRules loadTypology(
	const std::string& bucketShiftsCSVPath,
	const std::string& pejorativeTXTPath = "",
	const std::string& ameliorativeTXTPath = "",
	const std::string& abstractTXTPath = "");

evolResult evolveLexicon(
	const std::vector<wordEntry>& baseLexicon,
	const typologyRules& rules,
	const evolConfig& config);

void exportLogTXT(
	const std::string& filePath,
	const std::vector<std::string>& logEntries);

void exportLexiconCSV(
	const std::string& filePath,
	const std::vector<wordEntry>& lexicon);