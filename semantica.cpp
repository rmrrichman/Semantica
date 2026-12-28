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

		std::pair<std::string, std::string> forwardPair = { oldBucket, newBucket };
		if (rules.bucketShifts.contains(forwardPair)) {
			return rules.bucketShifts.at(forwardPair).description;
		}

		std::pair<std::string, std::string> reversePair = { newBucket, oldBucket };
		if (rules.bucketShifts.contains(reversePair)) {
			return "inverse " + rules.bucketShifts.at(reversePair).description;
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
		return entries;
	}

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

void typologyRules::addBucketShifts(
	const std::string& fromBucket,
	const std::string& toBucket,
	const std::string& description,
	const double relValue) {
	bucketShifts[{fromBucket, toBucket}] = { description, relValue };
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

std::map<std::pair<std::string, std::string>, bucketRelation> loadBucketShiftsCSV(
	const std::string& filePath,
	bool hasHeader) {
	std::map<std::pair<std::string, std::string>, bucketRelation> shifts;

	std::ifstream file(filePath);
	if (!file.is_open()) {
		return shifts;
	}

	std::string line;
	if (hasHeader) {
		std::getline(file, line); // discard header
	}

	while (std::getline(file, line)) {
		if (!line.empty() &&
			line.back() == '\r') {
			line.pop_back();
		}

		std::vector<std::string> cols = splitLine(line, ',');

		if (cols.size() < 4) {
			continue;
		}

		if (cols[0].empty()
			|| cols[1].empty()
			|| cols[2].empty()
			|| cols[3].empty()) {
			continue;
		}

		double relVal = 0.0;
		try {
			relVal = std::stod(cols[3]);
		}
		catch (const std::exception&) {
			continue;
		}			
		shifts[{cols[0], cols[1]}] = { cols[2], relVal };
	}

	return shifts;
}

typologyRules loadTypology(
	const std::string& bucketShiftsCSVPath,
	const std::string& pejorativeTXTPath,
	const std::string& ameliorativeTXTPath,
	const std::string& abstractTXTPath) {
	
	typologyRules rules;
	rules.bucketShifts = loadBucketShiftsCSV(bucketShiftsCSVPath);
	rules.pejorativeWords = loadWordListTXT(pejorativeTXTPath);
	rules.ameliorativeWords = loadWordListTXT(ameliorativeTXTPath);
	rules.abstractWords = loadWordListTXT(abstractTXTPath);

	return rules;
};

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
				weights.push_back(1.0);
			}
		}

		for (const auto& [pairKey, relation] : rules.bucketShifts) {
			std::string linkedBucket;
			if (pairKey.first == word.bucket) {
				linkedBucket = pairKey.second;
			}
			else if (pairKey.second == word.bucket) {
				linkedBucket = pairKey.first;
			}
			else {
				continue;
			}

			for (const std::string& meaning : bucketToMeanings[linkedBucket]) {
				if (meaning != word.meaning) {
					candidates.push_back({ meaning, linkedBucket });
					weights.push_back(relation.relValue);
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
			bool retainsOld = (probRoll(rng) < config.retentionRate);

			if (!retainsOld) {
				std::vector<candidate> altCandidates;
				for (const candidate& c : candidates) {
					if (c.meaning != chosen.meaning) {
						altCandidates.push_back(c);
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
			else {
				result.logEntries.push_back(
					"POLYSEMY (SPLIT): /" + word.ipa +
					"/ extended to '" + chosen.meaning +
					"' via " + driftType +
					" while keeping '" + word.meaning + "'");
			}
		}

		std::string oldMeaning = word.meaning;
		meaningOwner.erase(oldMeaning);
		word.meaning = chosen.meaning;
		word.bucket = chosen.bucket;
		meaningOwner[chosen.meaning] = idx;
		result.logEntries.push_back(
			"DRIFT (" + driftType + "): /" +
			word.ipa + "/: '" + oldMeaning +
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