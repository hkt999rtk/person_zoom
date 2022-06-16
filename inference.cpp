#include <opencv2/opencv.hpp>
#include <cstdio>
#include <sstream>
#include <unistd.h>
#include <sys/types.h>
#include "tensorflow/lite/interpreter.h"
#include "tensorflow/lite/kernels/register.h"
#include "tensorflow/lite/model.h"
#include "tensorflow/lite/tools/gen_op_registration.h"
#include "nms.h"
#include "util.h"
#include "INIReader.h"
#include <boost/algorithm/string.hpp>
#include "inference.h"

using namespace std;
using namespace cv;

InferenceManager::InferenceManager(string confName)
{
	m_defaultCount = 0;
	INIReader reader(confName);
	if (reader.ParseError() < 0) {
        clog << "error: can't load 'models.ini'\n";
		exit(1);
    }

	set<string> sections = reader.Sections();
	for (set<string>::iterator it = sections.begin(); it != sections.end(); ++it) {
		int width = reader.GetInteger(*it, "width", -1);
		int height = reader.GetInteger(*it, "height", -1);
		int channels = reader.GetInteger(*it, "channels", -1);
		int score = reader.GetInteger(*it, "score", 50);
		int iou = reader.GetInteger(*it, "iou", 50);
		int isDefault = reader.GetInteger(*it, "default", 0);
		string title = reader.Get(*it, "title", "unknown");
		string post = reader.Get(*it,"post", "ssd");
		if (width < 0 || height < 0 || channels < 0) {
			clog << "fail in loading model (width/height/channels) [" << *it << "]" << endl;
			continue;
		}
		string labels = reader.Get(*it, "classes", "");
		vector<string> words;
		boost::split(words, labels, boost::is_any_of(","), boost::token_compress_on);
		if (words.size() <= 1) {
			clog << "fail in loading model number of labels <= 1" << endl;
			continue;
		}

		GeneralOD *od = new GeneralOD(title, width, height, channels,
			score, iou, *it, words.size(), words);
		if (isDefault)
			od->setDefault();

		for_each(post.begin(), post.end(), [](char & c) {
			c = ::tolower(c);
		});
		od->setPostProcess(post);
		add(od);
		clog << "load model: " << *it;
		if (isDefault) {
			clog << " (default)";
		}
		clog << endl;
	}
}

InferenceManager::~InferenceManager()
{
}

void InferenceManager::add(ODInference *od)
{
	vec.push_back(od);
	if (od->isDefault()) {
		defaultVec.push_back(od);
	}
}

ODInference *InferenceManager::findOd(string name)
{
	if (vec.size()>=1) {
		if (name=="default") {
			if (defaultVec.size() == 0) {
				return vec[0];
			}
			ODInference *of = defaultVec[m_defaultCount];
			m_defaultCount = (m_defaultCount+1) % defaultVec.size();
			return of;
		} else {
			for (int i=0; i<vec.size(); i++) {
				if (name == vec[i]->getTitle()) {
					return vec[i];
				}
			}
		}
	}

	return NULL;
}

ODInference::ODInference(string title, int iWidth, int iHeight, int iNumCh,
	int score, int iou, string modelName,
	int numCategory, vector<string> &words)
{
	kModelName = modelName;
	kTitle = title;
	kNumCols = iWidth;
	kNumRows = iHeight;
	kNumChannels = iNumCh;
	kMaxImageSize = kNumCols * kNumRows * kNumChannels;
	kScoreThreshold = score;
	kIouThreshold = iou;
	kCategoryCount = numCategory;
	kCategoryLabels = words;
	kDefault = false;
	pthread_mutex_init(&m_mutex, NULL);
}

ODInference::~ODInference()
{
	pthread_mutex_destroy(&m_mutex); 
}

string ODInference::getClassName(int classId)
{
	return string(kCategoryLabels[classId]);
}

GeneralOD::GeneralOD(string title, int iWidth, int iHeight, int iNumCh,
	int score, int iou,
	string modelName, int numCategory,  vector<string> &labels):
	ODInference(title, iWidth, iHeight, iNumCh, score, iou, 
		modelName, numCategory, labels)
{
	kImageMode = INPUT_PADDING;
	modelSetup();
}

void ODInference::modelSetup()
{
	tflite::ErrorReporter* error_reporter = nullptr;
	error_reporter = &my_error_reporter;
	string filename = "deploy/" + kModelName + "/model.tflite";
	model = tflite::FlatBufferModel::BuildFromFile(filename.c_str());

	if ( !model ) {
		clog << "failed to mmap model" << endl;
		exit(0);
	}

	tflite::InterpreterBuilder(*model.get(), resolver)(&interpreter);

	TfLiteStatus allocate_status = interpreter->AllocateTensors();
	if (allocate_status != kTfLiteOk) {
		TF_LITE_REPORT_ERROR(error_reporter, "AllocateTensors() failed");
		exit(0);
	}
}

class NmsProc : public NmsCb
{
	protected:
		Mat *pImage;
		ODInference *infEngine;
		int numBox;
		int x_offset;
		int y_offset;
		vector<BoundingBox> bboxVec;

	public:
		NmsProc(Mat *img, int x_off, int y_off, ODInference *inference) {
			pImage = img;
			numBox = 0;
			x_offset = x_off;
			y_offset = y_off; 
			infEngine = inference;
		}
		virtual ~NmsProc() {}

	public:
		virtual int callback(BoundingBox &boundingBox);
		void addBox(BoundingBox bbox);
		void packJson(string &json);
		void packVector(vector<BoundingBox> &vec);
};

void NmsProc::addBox(BoundingBox bbox)
{
	bboxVec.push_back(static_cast<BoundingBox>(bbox));
}

int NmsProc::callback(BoundingBox &bb)
{
	Rect rect(bb.minX-x_offset, bb.minY-y_offset, bb.maxX-bb.minX+1, bb.maxY-bb.minY+1);
	string className = infEngine->getClassName(bb.classId);

	/* only detect person */
	if (infEngine->getClassName(bb.classId) == "person") {
		rectangle(*pImage, rect, Scalar(180,105,255), 2); // RGB
		addBox(bb);
	} else {
		//rectangle(*pImage, rect, Scalar(70, 255, 70), 2);
	}

#if 0
	printf("w=%d, h=%d\n", pImage->cols, pImage->rows);
	printf("boundbox xmin=%d, ymin=%d, xmax=%d, ymax=%d\n", 
		bb.minX, bb.minY, bb.maxX, bb.maxY);
#endif

#if 0
	char s[128];
	snprintf(s, sizeof(s), "%s (%d%%)", kCategoryLabels[bb.classId], bb.score);
	putText(*pImage, s, Point(bb.minX, bb.minY-5),
		FONT_HERSHEY_SIMPLEX, 1, Scalar(180,105,255), 1.5);
#endif

	return 0;
}

void NmsProc::packJson(string &s)
{
	ostringstream ss;
	ss << "[";
	for (int i=0; i<bboxVec.size(); i++) {
		BoundingBox bb = bboxVec[i];
		ss << "{\"minx\":" << bb.minX - x_offset << ", \"maxx\":" << bb.maxX - x_offset <<
		     ", \"miny\":" << bb.minY - y_offset << ", \"maxy\":" << bb.maxY - y_offset <<
			 ", \"score\":" << bb.score << 
			 ", \"id\":" << bb.classId <<
			 ", \"class\":\"" << infEngine->getClassName(bb.classId) << "\"}";
		if (i<bboxVec.size()-1) {
			ss << ",";
		}
	}
	ss << "]";

	s = ss.str();
}

void NmsProc::packVector(vector<BoundingBox> &vec)
{
	for (int i=0; i<bboxVec.size(); i++) {
		BoundingBox bb = bboxVec[i];
		bb.minX -= x_offset;
		bb.maxX -= x_offset;
		bb.minY -= y_offset;
		bb.maxY -= y_offset;
		vec.push_back(bb);
	}
}

void ODInference::detect(Mat &imgIn, Mat &imgOut, int &width, int &height, string &json)
{
	vector<BoundingBox> vec;
	detect(imgIn, imgOut, width, height, json, vec);
}

void ODInference::detect(Mat &imgIn, Mat &imgOut, int &width, int &height, vector<BoundingBox> &vec)
{
	string json;
	detect(imgIn, imgOut, width, height, json, vec);
}

void ODInference::detect(Mat &imgIn, Mat &imgOut, int &width, int &height, string &json, vector<BoundingBox> &vec)
{
	Mat dstImg;
	float x_ratio, y_ratio;
	int x_offset = 0, y_offset = 0;

	switch (kImageMode) {
		case INPUT_ORIGINAL:
			imgOut = imgIn;
			resize(imgIn, dstImg, Size(kNumCols, kNumRows), 0, 0, cv::INTER_AREA);
			x_ratio = (float)imgIn.cols / (float)kNumCols;
			y_ratio = (float)imgIn.rows / (float)kNumRows;
			break;

		case INPUT_CROP: {
				Rect cropRect;
				if (imgIn.cols >= imgIn.rows) {
					cropRect = Rect((imgIn.cols - imgIn.rows)/2, 0, imgIn.rows, imgIn.rows);
				} else {
					cropRect = Rect(0, (imgIn.rows - imgIn.cols)/2, imgIn.cols, imgIn.cols);
				}

				imgOut = Mat(imgIn, cropRect);
				x_ratio = (float)imgOut.cols / (float)kNumCols;
				y_ratio = (float)imgOut.rows / (float)kNumRows;
				resize(imgOut, dstImg, Size(kNumCols, kNumRows), 0, 0, cv::INTER_AREA);
			}
			break;

		case INPUT_PADDING: {
				Mat dst;
				if (imgIn.cols >= imgIn.rows) {
					dst = Mat(imgIn.cols,  imgIn.cols, CV_8UC3, Scalar(0,0,0));
					y_offset = (imgIn.cols - imgIn.rows)/2;
					imgIn.copyTo(dst.rowRange(y_offset, imgIn.rows+y_offset).colRange(0, imgIn.cols));
				} else {
					dst = Mat(imgIn.rows,  imgIn.rows, CV_8UC3, Scalar(0,0,0));
					x_offset = (imgIn.rows - imgIn.cols)/2;
					imgIn.copyTo(dst.rowRange(0, imgIn.rows).colRange(x_offset, imgIn.cols+x_offset));
				}
				x_ratio = (float)dst.cols / (float)kNumCols;
				y_ratio = (float)dst.rows / (float)kNumRows;
				resize(dst, dstImg, Size(kNumCols, kNumRows), 0, 0, cv::INTER_AREA);
				imgOut = imgIn;
			}
			break;
	}
	cvtColor(dstImg, dstImg, COLOR_BGR2RGB);

	pthread_mutex_lock(&m_mutex);
	int8_t *int8_data = 0;
	uint8_t *uint8_data = 0;
	float_t *float_data = 0;
	uint8_data = interpreter->typed_input_tensor<uint8_t>(0);
	int8_data = interpreter->typed_input_tensor<int8_t>(0);
	float_data = interpreter->typed_input_tensor<float_t>(0);
	uint8_t *in = dstImg.data;

	if (uint8_data) {
		memcpy(uint8_data, in, kMaxImageSize);
	} else if (int8_data) {
		int count = kMaxImageSize;
		while (count-->0) {
			*int8_data++ = (int8_t)(((int)(*in++))-128);
		}
	} else if (float_data) {
		int count = kMaxImageSize;
		while (count-->0) {
			*float_data++ = ((float)(*in++)) / 256.0;
		}
	}

	interpreter->Invoke();

	int numOutputTensor = interpreter->outputs().size();
	if (numOutputTensor != 4) {
		// TODO: show error here
	}

	int numBoxes, numClasses;
	NmsPostProcess nms;
	if (kPostProcess == "yolo") {
		for (int i=0; i<numOutputTensor; i++) {
			int outputTensorIndex = interpreter->outputs()[i];
			TfLiteIntArray *outputDims = interpreter->tensor(outputTensorIndex)->dims;
			for (int j=0; j<outputDims->size; j++) {
				if (j == 1) numBoxes = outputDims->data[j];
				if (i == 0 && j == 2) numClasses = outputDims->data[j];
			}
		}

		// Return a mutable pointer into the data of a given output tensor
		float_t *boxes = interpreter->typed_output_tensor<float_t>(1);
		float_t *scores = interpreter->typed_output_tensor<float_t>(0);
		for (int i=0; i<numBoxes; i++) {
			for (int j=0; j<numClasses; j++) {
				int score = (int)(scores[i * numClasses + j] * 100);
				if (score > kScoreThreshold) {
					float x = boxes[i*4];
					float y = boxes[i*4+1];
					float w = boxes[i*4+2];
					float h = boxes[i*4+3];
					int minX = x_ratio * (x - w / 2.0);
					int maxX = x_ratio * (x + w / 2.0);
					int minY = y_ratio * (y - h / 2.0);
					int maxY = y_ratio * (y + h / 2.0);
					BoundingBox box(minX, minY, maxX, maxY, score, j);
					nms.AddBoundingBox(box);
				}
			}
		}
	} else {
		// Google SSD
		float_t *boxes = interpreter->typed_output_tensor<float_t>(0);
		float_t *classIds = interpreter->typed_output_tensor<float_t>(1);
		float_t *scores = interpreter->typed_output_tensor<float_t>(2);
		int numBoxes = (int)(*interpreter->typed_output_tensor<float_t>(3));

		for (int i=0; i<numBoxes; i++) {
			int minX = (int)(x_ratio * kNumCols * boxes[i*4+1]);
			int minY = (int)(y_ratio * kNumRows * boxes[i*4]);
			int maxX = (int)(x_ratio * kNumCols * boxes[i*4+3]);
			int maxY = (int)(y_ratio * kNumRows * boxes[i*4+2]);
			int score = (int)(scores[i] * 100.0);
			int classId = (int) classIds[i];
			if (score > kScoreThreshold ) {
				BoundingBox bb(minX, minY, maxX, maxY, score, classId);
				nms.AddBoundingBox(bb);
			}
		}
	}

	NmsProc nmsCall(&imgOut, x_offset, y_offset, this);
	nms.Go(kIouThreshold, nmsCall); // overlay threshold

	nmsCall.packVector(vec);
	nmsCall.packJson(json);

	width = imgOut.cols;
	height = imgOut.rows;
	pthread_mutex_unlock(&m_mutex);
}

string packReturnValue(string title, int width, int height, int score, int iou, string &modelName, string &result, int ms)
{
	stringstream ss;
    ss << "{\"status\":\"ok\", \"elapsed_time\":" << ms 
		<< ",\"title\":\"" << title << "\"" 
		<< ",\"model\":" << "\"" << modelName << "\""
		<< ",\"width\":" << width << ",\"height\":" << height
		<< ",\"score\":" << score << ",\"iou\":"
		<< iou << ",\"detection\":" << result << "}";

	return ss.str();
}

string packFail(string reason)
{
	string o = "{\"status\":\"fail\", \"reason\":\"" + reason + "\"}";
	return o;
}

void InferenceManager::detect(Mat &imgIn, Mat &imgOut, string modelName, string &json)
{
	int start = get_current_ticks();

	ODInference *infEngine = findOd(modelName);
	if (infEngine) {
		int width = 0, height = 0;
		infEngine->detect(imgIn, imgOut, width, height, json);
		packReturnValue(infEngine->getTitle(), width, height,
			infEngine->getScore(), infEngine->getIou(),
			infEngine->getModelName(), json, get_current_ticks() - start);
	} else {
		// engine not found, fallback to default
		infEngine = findOd(string("default"));
		if (infEngine) {
			int width = 0, height = 0;
			infEngine->detect(imgIn, imgOut, width, height, json);
			packReturnValue(infEngine->getTitle(), width, height,
				infEngine->getScore(), infEngine->getIou(),
				infEngine->getModelName(), json, get_current_ticks() - start);
		} else {
			json = packFail("inference engine not found");
		}
	}
}

void InferenceManager::detect(Mat &imgIn, Mat &imgOut, string modelName, vector<BoundingBox> &vec)
{
	int start = get_current_ticks();

	ODInference *infEngine = findOd(modelName);
	if (infEngine) {
		int width = 0, height = 0;
		infEngine->detect(imgIn, imgOut, width, height, vec);
	} else {
		// engine not found, fallback to default
		infEngine = findOd(string("default"));
		if (infEngine) {
			int width = 0, height = 0;
			infEngine->detect(imgIn, imgOut, width, height, vec);
		}
	}
}

void InferenceManager::detectFile(string pi, string po, string modelName, string &json)
{
	Mat imgOut, imgIn = imread(pi);
	clog << "input image: " << pi << endl;
	if (!imgIn.data) {
		json = packFail(string("error: canot read file"));
	}
	detect(imgIn, imgOut, modelName, json);
	imwrite(po, imgOut);
}

string InferenceManager::enumerate()
{
	stringstream ss;

	ss << "[";
	for (int i=0; i<vec.size(); i++) {
		ss << "\"" << vec[i]->getTitle() << "\"";
		if (i<vec.size()-1) {
			ss << ",";
		}
	}
	ss << "]";

	string output;
	ss >> output;

	return output;
}
