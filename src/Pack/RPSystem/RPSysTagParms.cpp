#include <Pack/RPSystem.h>

/******************************************************************************
 *
 * RPSysTagParm
 *
 ******************************************************************************/

/**
 * @brief Constructor
 *
 * @param pParent Parent container
 * @param pTag Parameter tag
 */
RPSysTagParm::RPSysTagParm(RPSysTagParameters* pParent, TagType pTag)
    : mpTag(pTag), mpNext(NULL) {

    pParent->add(this);
}

/******************************************************************************
 *
 * RPSysPrimTagParm<int>
 *
 ******************************************************************************/

/**
 * @brief Reads the parameter's value
 *
 * @param rStream Input stream
 */
template <> void RPSysPrimTagParm<int>::read(EGG::Stream& rStream) {
    mValue = rStream.read_s32();
}

/**
 * @brief Writes the parameter's value
 *
 * @param rStream Output stream
 */
template <> void RPSysPrimTagParm<int>::write(EGG::Stream& rStream) {
    rStream.write_s32(mValue);
}

/**
 * @brief Prints the parameter's value
 */
template <> void RPSysPrimTagParm<int>::dump() {}

/******************************************************************************
 *
 * RPSysStringTagParm
 *
 ******************************************************************************/

/**
 * @brief Constructor
 *
 * @param pParent Parent container
 * @param pTag Parameter tag
 */
RPSysStringTagParm::RPSysStringTagParm(RPSysTagParameters* pParent,
                                       TagType pTag)
    : RPSysTagParm(pParent, pTag), mpValue(NULL) {}

/**
 * @brief Reads the parameter's value
 *
 * @param rStream Input stream
 */
void RPSysStringTagParm::read(EGG::Stream& rStream) {
    mpValue = const_cast<TagType>(rStream.readString(NULL, 0));
}

/**
 * @brief Writes the parameter's value
 *
 * @param rStream Output stream
 */
void RPSysStringTagParm::write(EGG::Stream& rStream) {
    rStream.writeString(const_cast<char*>(mpValue));
}

/**
 * @brief Prints the parameter's value
 */
void RPSysStringTagParm::dump() {}

/******************************************************************************
 *
 * RPSysTagParameters
 *
 ******************************************************************************/

/**
 * @brief Constructor
 *
 * @param pName Parameter group name
 */
RPSysTagParameters::RPSysTagParameters(TagType pName)
    : mpName(pName), mpParameters(NULL) {}

/**
 * @brief Reads the parameter's value
 *
 * @param rStream Input stream
 */
void RPSysTagParm::read(EGG::Stream& /* rStream */) {}

/**
 * @brief Writes the parameter's value
 *
 * @param rStream Output stream
 */
void RPSysTagParm::write(EGG::Stream& /* rStream */) {}

/**
 * @brief Prints the parameter's value
 */
void RPSysTagParm::dump() {}
