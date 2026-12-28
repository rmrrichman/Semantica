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
#include <iostream>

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

struct bucketProfile {
	std::string superDomain;
	std::set<std::string> tags;
};

struct typologyRules {
	std::map<std::string, bucketProfile> bucketProfiles;
	std::set<std::string> pejorativeWords;
	std::set<std::string> ameliorativeWords;
	std::set<std::string> abstractWords;
	std::map<std::pair<std::string, std::string>, std::string> domainPatterns;

	void addPejoratives(std::initializer_list<std::string> words);

	void addAmelioratives(std::initializer_list<std::string> words);

	void addAbstractWords(std::initializer_list<std::string> words);
};

std::map<std::string, bucketProfile> loadBucketProfilesCSV(
	const std::string& filePath,
	bool hasHeader = true);

std::vector<wordEntry> loadLexiconCSV(
	const std::string& filePath,
	int meaningColumn,
	int ipaColumn,
	int bucketColumn,
	bool hasHeader);

std::set<std::string> loadWordListTXT(const std::string& filePath);

std::map<std::pair<std::string, std::string>, std::string> loadDomainPatternsCSV(
	const std::string& filePath,
	bool hasHeader = true);

typologyRules loadTypology(
	const std::string& bucketProfilesCSVPath,
	const std::string& domainPatternsCSVPath = "",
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