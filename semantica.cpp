#include "semantica.h"

namespace {
	struct candidate {
		std::string meaning;
		std::string bucket;
	};

	std::vector<std::string> splitLine(
		std::string_view line,
		char delimiter) {
		std::vector<std::string> cols;
		size_t start = 0;

		while (true) {
			size_t end = line.find(delimiter, start);
			if (end == std::string_view::npos) {
				cols.emplace_back(line.substr(start));
				break;
			}
			cols.emplace_back(line.substr(start, end - start));
			start = end + 1;
		}

		return cols;
	}

	bool containsAny(
		const std::string& text,
		const std::set<std::string>& triggerWords) {
		std::string lowerText = text;

		for (char& c : lowerText) {
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		}

		for (const std::string& word : triggerWords) {
			if (lowerText.find(word) != std::string::npos) {
				return true;
			}
		}

		return false;
	}

	double getRelatedness(
		const std::string& bucketA,
		const std::string& bucketB,
		const typologyRules& rules) {
		if (!rules.bucketProfiles.contains(bucketA) ||
			!rules.bucketProfiles.contains(bucketB)) {
			return 0.0;
		}

		const auto& profA = rules.bucketProfiles.at(bucketA);
		const auto& profB = rules.bucketProfiles.at(bucketB);

		int sharedCount = 0;
		for (const auto& tags : profA.tags) {
			if (profB.tags.contains(tags)) {
				++sharedCount;
			};
		}

		auto score = sharedCount * 2.0;

		if (profA.superDomain == profB.superDomain) {
			score = score + 2.0;
		}

		if (score > 10.0) {
			score = 10.0;
		}

		return score;
	};

	std::string classifyDrift(
		const std::string& oldMeaning,
		const std::string& newMeaning,
		const std::string& oldBucket,
		const std::string& newBucket,
		const typologyRules& rules) {
		if (oldBucket == newBucket) {
			if (containsAny(newMeaning, rules.pejorativeWords)) {
				return "pejoration (internal degradation)";
			}
			return "metonymic shift within " + oldBucket;
		}

		if (rules.bucketProfiles.contains(oldBucket) &&
			rules.bucketProfiles.contains(newBucket)) {
			const auto& profA = rules.bucketProfiles.at(oldBucket);
			const auto& profB = rules.bucketProfiles.at(newBucket);

			// Check if user-def custom pattern for (profA.superDomain -> profB.superDomain)
			std::pair<std::string, std::string> forwardDom = { profA.superDomain, profB.superDomain };
			if (rules.domainPatterns.contains(forwardDom)) {
				return rules.domainPatterns.at(forwardDom);
			}

			// Check user-def pattern in reverse
			std::pair<std::string, std::string> reverseDom = { profB.superDomain, profA.superDomain };
			if (rules.domainPatterns.contains(reverseDom)) {
				return "inverse " + rules.domainPatterns.at(reverseDom);
			}

			// Check wildcard patterns(Animals -> "*")
			std::pair<std::string, std::string> wildTo = { profA.superDomain, "*" };
			if (rules.domainPatterns.contains(wildTo)) {
				return rules.domainPatterns.at(wildTo);
			}

			std::pair<std::string, std::string> wildFrom = { "*", profB.superDomain };
			if (rules.domainPatterns.contains(wildFrom)) {
				return rules.domainPatterns.at(wildFrom);
			}

			// Automatic fallback for all user-def domains
			if (profA.superDomain == profB.superDomain) {
				return "domain contiguity (" + profA.superDomain + ")";
			}

			std::vector<std::string> sharedTags;
			for (const auto& tag : profA.tags) {
				if (profB.tags.contains(tag)) {
					sharedTags.push_back(tag);
				}
			}

			std::string joinedTags;
			for (size_t i = 0; i < sharedTags.size(); ++i) {
				if (i > 0) {
					joinedTags += ", ";
				}
				joinedTags += sharedTags[i];
			}

			if (!sharedTags.empty()) {
				return profA.superDomain + " -> " + profB.superDomain + " shift (via " + joinedTags + ")";
			}
		}

		// Fallback trigger checks
		if (containsAny(newMeaning, rules.pejorativeWords) && !containsAny(oldMeaning, rules.pejorativeWords)) {
			return "pejoration (semantic downgrade)";
		}

		if (containsAny(newMeaning, rules.ameliorativeWords) && !containsAny(oldMeaning, rules.ameliorativeWords)) {
			return "amelioration (semantic upgrade)";
		}

		if (containsAny(newMeaning, rules.abstractWords) && !containsAny(oldMeaning, rules.abstractWords)) {
			return "abstraction (concrete -> conceptual)";
		}

		return "metaphorical extension";
	};
}

std::vector<wordEntry> loadLexiconCSV(
	const std::string& filePath,
	int meaningColumn,
	int ipaColumn,
	int bucketColumn,
	bool hasHeader) {
	std::vector<wordEntry> entries;

	std::ifstream file(filePath);
	if (!file.is_open()) {
		std::cout << "DEBUG: Could not open file '" << filePath << "'\n";
		return entries;
	}
	std::cout << "DEBUG: Opened '" << filePath << "' successfully!\n";

	std::string line;
	if (hasHeader) {
		std::getline(file, line);
	}

	while (std::getline(file, line)) {
		if (!line.empty() &&
			line.back() == '\r') {
			line.pop_back();
		}

		std::vector<std::string> cols = splitLine(line, ',');

		int maxCol = std::max({ meaningColumn, ipaColumn, bucketColumn });
		if (cols.size() <= maxCol) {
			continue;
		}

		wordEntry entry;
		entry.meaning = cols[meaningColumn];
		entry.ipa = cols[ipaColumn];
		entry.bucket = cols[bucketColumn];

		if (entry.meaning.empty() ||
			entry.ipa.empty() ||
			entry.bucket.empty()) {
			continue;
		}

		entries.push_back(entry);
	}

	return entries;
}

void typologyRules::addPejoratives(
	std::initializer_list<std::string> words
) {
	pejorativeWords.insert(words.begin(), words.end());
}

void typologyRules::addAmelioratives(
	std::initializer_list<std::string> words
) {
	ameliorativeWords.insert(words.begin(), words.end());
}

void typologyRules::addAbstractWords(
	std::initializer_list<std::string> words
) {
	abstractWords.insert(words.begin(), words.end());
}

std::set<std::string> loadWordListTXT(const std::string& filePath) {
	std::set<std::string> words;
	if (filePath.empty()) {
		return words;
	}

	std::ifstream file(filePath);
	if (!file.is_open()) {
		return words;
	}

	std::string line;
	while (std::getline(file, line)) {
		if (!line.empty() &&
			line.back() == '\r') {
			line.pop_back();
		}

		if (line.empty()) {
			continue;
		}

		for (char& c : line) {
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		}

		words.insert(line);
	}

	return words;
}

std::map<std::string, bucketProfile> loadBucketProfilesCSV(
	const std::string& filePath,
	bool hasHeader) {
	std::map<std::string, bucketProfile> profiles;

	std::ifstream file(filePath);
	if (!file.is_open()) {
		return profiles;
	}

	std::string line;
	if (hasHeader) {
		std::getline(file, line);
	}

	while (std::getline(file, line)) {
		if (!line.empty() && line.back() == '\r') {
			line.pop_back();
		}

		std::vector<std::string> cols = splitLine(line, ',');
		if (cols.size() < 3 || cols[0].empty() || cols[1].empty()) {
			continue;
		}

		bucketProfile prof;
		prof.superDomain = cols[1];

		std::vector<std::string> rawTags = splitLine(cols[2], '|');
		for (const auto& tag : rawTags) {
			if (!tag.empty()) {
				prof.tags.insert(tag);
			}
		}

		profiles[cols[0]] = prof;
	}

	return profiles;
}

std::map<std::pair<std::string, std::string>, std::string> loadDomainPatternsCSV(
	const std::string& filePath,
	bool hasHeader) {
	std::map<std::pair<std::string, std::string>, std::string> patterns;
	if (filePath.empty()) {
		return patterns;
	}

	std::ifstream file(filePath);
	if (!file.is_open()) {
		return patterns;
	}

	std::string line;
	if (hasHeader) {
		std::getline(file, line);
	}

	while (std::getline(file, line)) {
		if (!line.empty() && line.back() == '\r') {
			line.pop_back();
		}

		std::vector<std::string> cols = splitLine(line, ',');
		if (cols.size() < 3 || cols[0].empty() || cols[1].empty() || cols[2].empty()) {
			continue;
		}

		patterns[{ cols[0], cols[1] }] = cols[2];
	}

	return patterns;
}

typologyRules loadTypology(
	const std::string& bucketProfilesCSVPath,
	const std::string& domainPatternsCSVPath,
	const std::string& pejorativeTXTPath,
	const std::string& ameliorativeTXTPath,
	const std::string& abstractTXTPath) {

	typologyRules rules;
	rules.bucketProfiles = loadBucketProfilesCSV(bucketProfilesCSVPath);
	rules.domainPatterns = loadDomainPatternsCSV(domainPatternsCSVPath);
	rules.pejorativeWords = loadWordListTXT(pejorativeTXTPath);
	rules.ameliorativeWords = loadWordListTXT(ameliorativeTXTPath);
	rules.abstractWords = loadWordListTXT(abstractTXTPath);

	return rules;
}

evolResult evolveLexicon(
	const std::vector<wordEntry>& baseLexicon,
	const typologyRules& rules,
	const evolConfig& config) {

	evolResult result;
	result.evolvedLexicon = baseLexicon;

	if (result.evolvedLexicon.empty()) {
		return result;
	}

	std::mt19937_64 rng(config.randomSeed);
	std::uniform_real_distribution<double> probRoll(0.0, 1.0);

	std::map<std::string, std::vector<std::string>> bucketToMeanings;
	std::map<std::string, size_t> meaningOwner;

	for (size_t i = 0; i < result.evolvedLexicon.size(); ++i) {
		const wordEntry& entry = result.evolvedLexicon[i];
		meaningOwner[entry.meaning] = i;

		std::vector<std::string>& bucketList = bucketToMeanings[entry.bucket];
		if (std::find(bucketList.begin(), bucketList.end(), entry.meaning) == bucketList.end()) {
			bucketList.push_back(entry.meaning);
		}
	}


	std::vector<size_t> indices(result.evolvedLexicon.size());

	std::iota(indices.begin(), indices.end(), 0);
	std::shuffle(indices.begin(), indices.end(), rng);

	for (size_t idx : indices) {
		if (probRoll(rng) >= config.driftRate) {
			continue;
		}

		wordEntry& word = result.evolvedLexicon[idx];

		std::vector<candidate> candidates;
		std::vector<double> weights;

		for (const std::string& meaning : bucketToMeanings[word.bucket]) {
			if (meaning != word.meaning) {
				candidates.push_back({ meaning, word.bucket });
				weights.push_back(8.0);
			}
		}

		for (const auto& [otherBucket, profile] : rules.bucketProfiles) {
			if (otherBucket == word.bucket) {
				continue;
			}

			double relScore = getRelatedness(word.bucket, otherBucket, rules);
			if (relScore <= 0.0) {
				continue;
			}

			for (const std::string& meaning : bucketToMeanings[otherBucket]) {
				if (meaning != word.meaning) {
					candidates.push_back({ meaning, otherBucket });
					weights.push_back(relScore);
				}
			}
		}

		if (candidates.empty()) {
			continue;
		}

		std::discrete_distribution<size_t> weightedDist(weights.begin(), weights.end());
		size_t randomIndex = weightedDist(rng);
		const candidate& chosen = candidates[randomIndex];

		std::string driftType = classifyDrift(
			word.meaning,
			chosen.meaning,
			word.bucket,
			chosen.bucket,
			rules
		);

		if (meaningOwner.contains(chosen.meaning)) {
			size_t occupantIdx = meaningOwner[chosen.meaning];

			// Count how many words currently express word.meaning
			int currentSpeakers = 0;
			for (const auto& entry : result.evolvedLexicon) {
				if (entry.meaning == word.meaning) {
					++currentSpeakers;
				}
			}
				// Never abandon a meaning if this word is the only expression
				bool retainsOld = (currentSpeakers <= 1) || (probRoll(rng) < config.retentionRate);

				if (retainsOld) {
					result.logEntries.push_back(
						"POLYSEMY (SPLIT): /" + word.ipa +
						"/ extended to '" + chosen.meaning +
						"' via " + driftType +
						" while keeping '" + word.meaning + "'");

					wordEntry splitEntry{ word.ipa, chosen.meaning, chosen.bucket };
					result.evolvedLexicon.push_back(splitEntry);
					meaningOwner[chosen.meaning] = result.evolvedLexicon.size() - 1;
					continue;
				}
				else {
					const std::string& victimBucket = result.evolvedLexicon[occupantIdx].bucket;
					std::vector<candidate> altCandidates;

					for (const std::string& m : bucketToMeanings[victimBucket]) {
						if (m != chosen.meaning) {
							altCandidates.push_back({ m, victimBucket });
						}
					}
					for (const auto& [otherBucket, profile] : rules.bucketProfiles) {
						if (otherBucket != victimBucket && getRelatedness(victimBucket, otherBucket, rules) > 0.0) {
							for (const std::string& m : bucketToMeanings[otherBucket]) {
								if (m != chosen.meaning) {
									altCandidates.push_back({ m, otherBucket });
								}
							}
						}
					}

					if (!altCandidates.empty()) {
						std::uniform_int_distribution<size_t> altPick(0, altCandidates.size() - 1);
						const candidate& newHome = altCandidates[altPick(rng)];
						std::string pushType = classifyDrift(
							chosen.meaning,
							newHome.meaning,
							chosen.bucket,
							newHome.bucket,
							rules);

						result.evolvedLexicon[occupantIdx].meaning = newHome.meaning;
						result.evolvedLexicon[occupantIdx].bucket = newHome.bucket;
						meaningOwner[newHome.meaning] = occupantIdx;
						result.logEntries.push_back(
							"PUSH (" + pushType + "): /" +
							result.evolvedLexicon[occupantIdx].ipa +
							"/ kicked out of '" + chosen.meaning +
							"' -> '" + newHome.meaning + "'");
					}
				}
			}

			std::string oldMeaning = result.evolvedLexicon[idx].meaning;
			meaningOwner.erase(oldMeaning);
			result.evolvedLexicon[idx].meaning = chosen.meaning;
			result.evolvedLexicon[idx].bucket = chosen.bucket;
			meaningOwner[chosen.meaning] = idx;
			result.logEntries.push_back(
				"DRIFT (" + driftType + "): /" +
				result.evolvedLexicon[idx].ipa + "/: '" + oldMeaning +
				"' -> '" + chosen.meaning + "'");
		}
		return result;
}

void exportLogTXT(
	const std::string& filePath,
	const std::vector<std::string>& logEntries) {

	std::ofstream file(filePath);
	if (!file.is_open()) {
		return;
	}

	for (auto& entry : logEntries) {
		file << entry << "\n";
	}
}

void exportLexiconCSV(
	const std::string& filePath,
	const std::vector<wordEntry>& lexicon) {
	std::map<std::string, std::vector<std::string>> meaningToIPAs;
	std::map<std::string, std::string> meaningToBucket;

	for (auto& entry : lexicon) {
		meaningToIPAs[entry.meaning].push_back("/" + entry.ipa + "/");
		meaningToBucket[entry.meaning] = entry.bucket;
	}

	std::ofstream file(filePath);
	if (!file.is_open()) {
		return;
	}

	file << "English Equivalent,Associated Words, Semantic Category\n";

	for (const auto& [meaning, ipaList] : meaningToIPAs) {
		std::string joinedIPAs;
		for (size_t i = 0; i < ipaList.size(); ++i) {
			if (i > 0) {
				joinedIPAs += ", ";
			}
			joinedIPAs += ipaList[i];
		}

		file << "\"" << meaning << "\",\"" << joinedIPAs << "\",\"" << meaningToBucket[meaning] << "\"\n";
	}
}